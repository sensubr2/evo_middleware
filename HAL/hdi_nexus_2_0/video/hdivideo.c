#include "bstd.h"           /* standard types */
#include "bkni.h"

#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "ucos.h"           /* OSQPostToCore */

#include "hdidemux.h"
#include "hdisectn.h"
#include "hdivideo.h"
#include "hdievent.h"
#include "hx_vcr.h"         /* CORE functions */

#include "nexus_base.h"
#include "nexus_core_utils.h"
#include "nexus_platform.h"
#include "nexus_display.h"
#include "nexus_video_decoder.h"
#include "nexus_video_window.h"
#include "nexus_display_vbi.h"
#include "nexus_video_decoder_extra.h"
#include "nexus_video_adj.h"
#include "nexus_surface_client.h"

#include "nxclient.h"
#include "nexus_core_priv.h"

#include "hdidemux_impl.h"
#include "hdisectn_impl.h"
#include "hdiaudio_impl.h"
#include "hdivideo_impl.h"
#include "hdiscart_impl.h"

#include "bcmastm.h"
#include "ntimer.h"
#include "bspcfg.h"         /* Platform specific defines */

#include "diagout.h"

#ifdef _DEBUG
#define DBG_MSG_VIDEO(X)        //NEXUS_SHIM_MSG(X)
#define DBG_WRN_VIDEO(X)        //NEXUS_SHIM_WRN(X)
#define DBG_ERR_VIDEO(X)        NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_VIDEO(X)
#define DBG_WRN_VIDEO(X)
#define DBG_ERR_VIDEO(X)
#endif //_DEBUG

BDBG_MODULE(hdivideo);

/****************************************************************************
    Macros, Defines and Enums
****************************************************************************/
#define HDI_MAX_WINDOW_SCALE    32768
#define HDI_MAX_VIDEO_STANDARD  CS_PAL_H

/* BSPCFG_MAX_NUMBER_DECODER needs to be moved to BSPCFG */
#define LINE_MODE_625_SIZE      576
#define LINE_MODE_525_SIZE      480
#define DATAFLOW_STUCK_COUNT    5       /* 2 Number of times we need to see "stuck" */
#define THRESHOLD_ARC_4_3_16_9  155     /* ((16/9 - 4/3)/2 + (4/3))*100*/
#define DFLT_PREROLL_RATE       1
#define SYNC_ENABLED_DELAY_MS   1000    /* Allow time for syncs to settle */
#define STOP_DECODER_IN_STANDBY 1

/* These are defined by the NDS HDI Reference Manual, Sec 11.5.6.
   They are the values used in the change_mask of the VideoStatus
*/
typedef enum {
    HDI_StateChange_eRunState  = 0x01,
    HDI_StateChange_eHorzSize  = 0x02,
    HDI_StateChange_eVertSize  = 0x04,
    HDI_StateChange_eAspect    = 0x08,
    HDI_StateChange_eFrameRate = 0x10,
    HDI_StateChange_eLine      = 0x20
} HDI_StateChange;

/****************************************************************************
    STRUCTURE DEFINITIONS
****************************************************************************/
/* User data local states - Not set in the decoder. */
typedef struct BCMVIDEO_UserDataCCInfo {
    BOOLEAN                     enableUserData;
    BOOLEAN                     enableCCEncode;
    BOOLEAN                     enableSeq;
    BOOLEAN                     enableGOP;
    BOOLEAN                     enablePicture;
    BOOLEAN                     enablePictureCodingExt;
} BCMVIDEO_UserDataCCInfo;

/* All things associated with a decoder device */
typedef struct
{
    XCONNECTION         xconn;
    BOOLEAN             bIsEnabled;
    BOOLEAN             bIsDecoding; /* State of the decoder */
    BOOLEAN             bIsStarted;  /* State of the driver */
    BOOLEAN             bIsStalled;
    BOOLEAN             bVideoEnabled;
    BOOLEAN             bVideoPlaneEnabled;
    BOOLEAN             bLetterboxEnabled;
    BOOLEAN             bPillarboxEnabled;

    TV_ASPECT_RATIOS    tvAspectRatio;
    TV_ASPECT_RATIOS    hd_tvAspectRatio;

    unsigned            numDecodedPictures;
    unsigned            stuckCount;

    /* Source (input) Window Control. This is associated w/ a decoder */
    BOOLEAN             bInputIsSet;
    BOOLEAN             bInputEnabled;
    NEXUS_Rect          input;

    /* Output (display) Window Control. This may have to be moved to a
       display path structure
    */
    BOOLEAN             bOutputIsSet;
    BOOLEAN             bOutputEnabled;
    NEXUS_Rect          output;

    /* NEXUS decoder handle and callbacks */
    NEXUS_SimpleVideoDecoderHandle    hDecoder;

    VIDEO_STATUS            videoStatus;

    BCMVIDEO_UserDataCCInfo userDataFlags;

    UBYTE                   ManualPanValue;
    BOOLEAN                 bManualPanSet;
    BOOLEAN                 bManualPanEnabled;

    unsigned int            enable_decoder_count;

} VIDEO_Decoder;

typedef struct
{
    DEVICE_NO                               currentDevice;
    VIDEO_Decoder                           decoder[BSPCFG_MAX_NUMBER_DECODER];

    NEXUS_VideoDecoder_ChannelChangeMode    eChannelChangeMode;

    BOOLEAN                                 bFrameTickEnable;
    BOOLEAN                                 bSyncsEnabled;
    BOOLEAN                                 bTeletextStarted;

    OPERATING_MODES                         operatingMode;
    VIDEO_STANDARDS                         eVideoStandard;

    USHORT                                  videoWidth;
    USHORT                                  videoHeight;

    DECODER_OUTPUT_CAPABILITY               stOutputCap;

    Mutex_t                                 *hVideoMutex;
    BOOLEAN                                 bHdmiHotPlug;

} VIDEO_Context;


/****************************************************************************
    Global Variables
****************************************************************************/
VIDEO_Context *pHdiVideo;

/****************************************************************************
    Static Function Prototypes
****************************************************************************/
static unsigned int upow10(unsigned int p);

static int32_t Video_GetLipsyncDelay(void);

static void Video_SourceChanged_Callback(void *context, int param);
static void Video_StreamChanged_Callback(void *context, int param);
static void Video_FirstPtsPassed_Callback(void *context, int param);
static void Video_DemuxChanged_Callback(void *context, int param);
static void Video_dataReady_Callback(void *context, int param);

static void Video_Monitor_DataFlow(VIDEO_Decoder *pDecoder);
static HDI_STATUS Video_GetVideoStatus(VIDEO_Decoder *pDecoder, VIDEO_STATUS *pVideoStatus);
static HDI_STATUS Video_CompareVideoStatus(VIDEO_STATUS * pOldStatus, VIDEO_STATUS * pNewStatus, USHORT * pChangeMask);
static HDI_STATUS Video_CheckInputScale(NEXUS_Rect * inRect, NEXUS_Rect * outRect);
static HDI_STATUS Video_SetAspectCorrectionMode(VIDEO_Decoder * pDecoder);
static HDI_STATUS Video_StartDecoder(VIDEO_Decoder * pDecoder);
static HDI_STATUS Video_StopDecoder(VIDEO_Decoder * pDecoder, NEXUS_VideoDecoder_ChannelChangeMode channelChangeMode);


void *get_video_decoder(void)
{
    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "TBD - please change this....0x%X", g_BspCfgHandles.hVideoDecoder[0]));
    return g_BspCfgHandles.hVideoDecoder[0];
}

#define DECODER_FEATURE_4K 0x00000001

typedef struct decoder_device_cap
{
    ULONG features;

}HDISHIM_DECODER_DEVICE_CAP;

HDI_STATUS HDISHIMGetDecoderDeviceCapability(DEVICE_NO decoder, HDISHIM_DECODER_DEVICE_CAP *capability)
{
    if(NULL == capability)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pDecoder->hDecoder is NULL"));
        return NOT_OK;
    }
    capability->features = DECODER_FEATURE_4K;
    return OK;
}

void set_video_decoder()
{
    pHdiVideo->decoder[0].hDecoder = g_BspCfgHandles.hVideoDecoder[0];
}

#define VIDEO_SOURCE_CHANGED_EVENT      1
#define VIDEO_STREAM_CHANGED_EVENT      2
#define VIDEO_FIRST_PTS_PASSED_EVENT    3
#define VIDEO_DATA_READY_EVENT          4
#define VIDEO_DEMUX_CHANGED_EVENT       5

typedef struct _video_update_pl
{
    unsigned int    enable_decoder_count;
    VIDEO_Decoder   *pst_decoder;

} video_update_pl;

#define     video_update_q_size        255
OS_EVENT    *video_update_ev_queue;
void        *video_update_queue[video_update_q_size];
static void Video_Update_Task(void *param);

HDI_STATUS VIDEO_Init(void)
{
    uint16_t                        Count;
    DEVICE_NO                       decoder     = 0;
    HDI_STATUS                      hdiStatus   = OK;
    NEXUS_Error                     nerror;
    NEXUS_VideoFormatInfo           formatInfo;
    NxClient_DisplaySettings        stDisplaySettings;
    NEXUS_SimpleVideoDecoderPictureQualitySettings stSVDPQsettings;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Init"));

    do
    {
        if(NULL == (pHdiVideo = shim_memory_alloc(sizeof(VIDEO_Context))))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "out of memory"));
            break;
        }
        memset(pHdiVideo, 0x00, sizeof(VIDEO_Context));

        if(OK != Mutex_Init(&pHdiVideo->hVideoMutex, NULL))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hVideoMutex creation fails"));
            break;
        }
        pHdiVideo->operatingMode        = NORMAL_MODE;
        pHdiVideo->eChannelChangeMode   = NEXUS_VideoDecoder_ChannelChangeMode_eMute;
        pHdiVideo->eVideoStandard       = CS_PAL_BG;    /* Initialize video standard */

        NxClient_GetDisplaySettings(&stDisplaySettings);
        stDisplaySettings.format = NEXUS_VideoFormat_e1080i50hz;
        nerror = NxClient_SetDisplaySettings(&stDisplaySettings);

        NEXUS_VideoFormat_GetInfo(stDisplaySettings.format, &formatInfo);

        pHdiVideo->videoWidth  = formatInfo.digitalWidth;
        pHdiVideo->videoHeight = formatInfo.digitalHeight;

        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "digitalWidth %d, digitalHeight %d", formatInfo.digitalWidth, formatInfo.digitalHeight));

        if(NULL == (video_update_ev_queue = OSQCreate(video_update_queue, video_update_q_size)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "video_update_ev_queue is NULL"));
            break;
        }

        if(OK != OSAddTask(Video_Update_Task, 150, NULL, 32 * 1024))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error in creating Video_Update_Task"));
            break;
        }

        for(Count = 0; Count < BSPCFG_MAX_NUMBER_DECODER; Count++)
        {
            VIDEO_Decoder               *pDecoder;
            NxClient_DisplaySettings    displaySettings;

            pDecoder = &(pHdiVideo->decoder[decoder]);

            if(NULL == (pDecoder->hDecoder = g_BspCfgHandles.hVideoDecoder[Count]))
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pDecoder->hDecoder is NULL"));
                hdiStatus = NOT_OK;
                break;
            }
            pDecoder->bVideoPlaneEnabled    = TRUE;
            pDecoder->tvAspectRatio         = AR16_9;
            pDecoder->hd_tvAspectRatio      = AR16_9;

            /* Initialize the video status. Don't use 0 because we won't detect the initial
               configuration change on any setting that results in a value of 0
            */
            memset(&pDecoder->videoStatus, 0xFF, sizeof(pDecoder->videoStatus));

            pDecoder->videoStatus.state = VIDEO_STOPPED;

            /* Setup the initial Aspect Correction mode */
            Video_SetAspectCorrectionMode(pDecoder);

            NxClient_GetDisplaySettings(&displaySettings);
            displaySettings.aspectRatio                             = NEXUS_DisplayAspectRatio_eAuto;
            displaySettings.hdmiPreferences.enabled                 = TRUE;
            displaySettings.hdmiPreferences.followPreferredFormat   = TRUE;
            nerror = NxClient_SetDisplaySettings(&displaySettings);

            DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NxClient_SetDisplaySettings returns %d", nerror));
        }
        pHdiVideo->bSyncsEnabled = TRUE;

        NEXUS_SimpleVideoDecoder_GetPictureQualitySettings(pHdiVideo->decoder[decoder].hDecoder, &stSVDPQsettings);
        stSVDPQsettings.mad.deinterlace = true;
        nerror = NEXUS_SimpleVideoDecoder_SetPictureQualitySettings(pHdiVideo->decoder[decoder].hDecoder, &stSVDPQsettings);

        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NEXUS_SimpleVideoDecoder_SetPictureQualitySettings returns %d", nerror));

        /* Inform the core about the number of av decoders and capabilities */
        {
            DECODER_CAPABILITY dec_cap;

            dec_cap.capability = DEC_VIDEO | DEC_AUDIO | DEC_PES_STREAM_DATA | DEC_WST;

            pHdiVideo->stOutputCap.capability = HDMI_PORT_BIT;

            CORESetAVDecodersXt(BSPCFG_MAX_NUMBER_DECODER);
            CORESetDecoderCapabilitiesXt(decoder, &dec_cap);
            CORESetDecoderOutputXt(decoder, &pHdiVideo->stOutputCap);
        }
        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hdiStatus %d", hdiStatus));
    }while(0);

    return hdiStatus;
}

extern unsigned int ser_chge_time_ticks, ser_chge_time_milli_secs;

HDI_STATUS VIDEO_EnableDecoder(XCONNECTION xconn, DEVICE_NO decoder)
{
    NEXUS_Error                             rc;
    HDI_STATUS                              hdiStatus = OK;
    VIDEO_Decoder                           *pDecoder;
    NEXUS_VideoDecoderSettings              decoderSettings;
    NEXUS_VideoDecoderExtendedSettings      extradecoderSettings;
    NEXUS_SimpleVideoDecoderStartSettings   simpleVideoDecoder;
    static unsigned int                     enable_decoder_count = 0;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, xconn %d", decoder, xconn));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        pHdiVideo->currentDevice = decoder;

        if(pDecoder->bIsEnabled)
        {
            if(pDecoder->xconn == xconn)
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder already enabled for the same xconn %d ", xconn));
                hdiStatus = OK;
                break;
            }
            else
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder already enabled for the different xconn %d ", xconn));
                hdiStatus = NOT_OK;
                break;
            }
        }
        pDecoder->enable_decoder_count = ++enable_decoder_count;

        NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&simpleVideoDecoder);
        simpleVideoDecoder.displayEnabled = true;
        NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&simpleVideoDecoder);

        NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);

        decoderSettings.channelChangeMode = pHdiVideo->eChannelChangeMode;

        decoderSettings.sourceChanged.callback  = Video_SourceChanged_Callback;
        decoderSettings.sourceChanged.context   = pDecoder;
        decoderSettings.sourceChanged.param     = pDecoder->enable_decoder_count;

        decoderSettings.streamChanged.callback  = Video_StreamChanged_Callback;
        decoderSettings.streamChanged.context   = pDecoder;
        decoderSettings.streamChanged.param     = pDecoder->enable_decoder_count;

        decoderSettings.firstPtsPassed.callback = Video_FirstPtsPassed_Callback;
        decoderSettings.firstPtsPassed.context  = pDecoder;
        decoderSettings.firstPtsPassed.param    = pDecoder->enable_decoder_count;

        if(pDecoder->bVideoEnabled)
        {
            decoderSettings.mute = false;
        }
        else
        {
            decoderSettings.mute = true;
        }

        if(NEXUS_SUCCESS != (rc = NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SimpleVideoDecoder_SetSettings failed %d ", rc));
            hdiStatus = NOT_OK;
            break;
        }
        NEXUS_SimpleVideoDecoder_GetExtendedSettings(pDecoder->hDecoder, &extradecoderSettings);

        extradecoderSettings.dataReadyCallback.callback = Video_dataReady_Callback;
        extradecoderSettings.dataReadyCallback.context  = pDecoder;
        extradecoderSettings.dataReadyCallback.param    = pDecoder->enable_decoder_count;

        if(NEXUS_SUCCESS != (rc = NEXUS_SimpleVideoDecoder_SetExtendedSettings(pDecoder->hDecoder, &extradecoderSettings)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_VideoDecoder_SetExtendedSettings failed %d ", rc));
            hdiStatus = NOT_OK;
            break;
        }
        DEMUX_RegisterVideoCallback(Video_DemuxChanged_Callback, pDecoder, 0);

        pDecoder->xconn         = xconn;
        pDecoder->bIsEnabled    = TRUE;

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS VIDEO_DisableDecoder(DEVICE_NO decoder)
{
    NEXUS_Error                             rc;
    HDI_STATUS                              hdiStatus = OK;
    VIDEO_Decoder                           *pDecoder;
    NEXUS_SimpleVideoDecoderStartSettings   simpleVideoDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld", decoder));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &pHdiVideo->decoder[decoder];

        NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&simpleVideoDecoder);
        simpleVideoDecoder.displayEnabled = false;
        NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&simpleVideoDecoder);

        DEMUX_RegisterVideoCallback(NULL, NULL, 0);

        pHdiVideo->decoder[decoder].bIsEnabled = FALSE;
    }
    while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIEnableVideoXt(DEVICE_NO decoder, BOOLEAN video_enabled)
{
    NEXUS_Error                 rc;
    HDI_STATUS                  hdiStatus = OK;
    VIDEO_Decoder               *pDecoder;
    NEXUS_VideoDecoderSettings  decoderSettings;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "video_enabled %d", video_enabled));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        if ((video_enabled != TRUE) && (video_enabled != FALSE))
        {
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(pDecoder->bVideoEnabled == video_enabled)
        {
            hdiStatus = OK;
            break;
        }
        pDecoder->bVideoEnabled = video_enabled;

        if(pDecoder->bIsEnabled == FALSE)
        {
            hdiStatus = OK;
            break;
        }

        NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);
        if(video_enabled)
        {
            decoderSettings.mute = false;
        }
        else
        {
            decoderSettings.mute = true;
        }

        if(NEXUS_SUCCESS != (rc = NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
            hdiStatus = NOT_OK;
            break;
        }

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIEnableVideoPlaneXt(DEVICE_NO decoder, BOOLEAN video_plane_enabled)
{
    NEXUS_Error                 rc;
    HDI_STATUS                  hdiStatus = OK;
    VIDEO_Decoder               *pDecoder;
    NEXUS_SurfaceClientSettings stHdVideoSurfaceClientsettings;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "video_plane_enabled %d", video_plane_enabled));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        else if((video_plane_enabled != TRUE) && (video_plane_enabled != FALSE))
        {
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(pDecoder->bVideoPlaneEnabled == video_plane_enabled)
        {
            break;
        }

        if(pHdiVideo->operatingMode != NORMAL_MODE)
        {
            break;
        }

        NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &stHdVideoSurfaceClientsettings);

        stHdVideoSurfaceClientsettings.composition.visible = video_plane_enabled;

        if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                    &stHdVideoSurfaceClientsettings)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
            hdiStatus = NOT_OK;
            break;
        }
        pDecoder->bVideoPlaneEnabled = video_plane_enabled;

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hdiStatus %d", hdiStatus));

    return hdiStatus;
}

HDI_STATUS HDIEnableSyncs(BOOLEAN syncs_enabled)
{
    /* ayappanc TBD depricated ???? */
    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, syncs_enabled %d", syncs_enabled));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIStartVideoXt(DEVICE_NO decoder)
{
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld", decoder));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d is not enabled", decoder));
            break;
        }

        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(pDecoder->bIsStarted)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Already started"));
            break;
        }

        if(pHdiVideo->operatingMode != NORMAL_MODE)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Box in standby state"));
            break;
        }

        if(OK != (hdiStatus = Video_StartDecoder(pDecoder)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
            break;
        }
        pDecoder->bIsStarted = TRUE;

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIStopVideoXt(DEVICE_NO decoder, VIDEO_STOP_MODES video_stop_mode)
{
    HDI_STATUS                              hdiStatus = OK;
    VIDEO_Decoder                           *pDecoder;
    NEXUS_VideoDecoder_ChannelChangeMode    eChannelChangeMode;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, video_stop_mode %d", decoder, video_stop_mode));

    do
    {
        if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d is not enabled", decoder));
            break;
        }
        pDecoder = &pHdiVideo->decoder[decoder];

        if(pDecoder->bIsStarted == FALSE)
        {
            DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "video decoder is already stopped", decoder));
            hdiStatus = OK;
            break;
        }

        switch(video_stop_mode)
        {
            case FZ_BLACK:
                eChannelChangeMode = NEXUS_VideoDecoder_ChannelChangeMode_eMute;
            break;

            case FZ_FRAME:
                eChannelChangeMode = NEXUS_VideoDecoder_ChannelChangeMode_eHoldUntilTsmLock;
            break;

            case FZ_DEFAULT:
                eChannelChangeMode = pHdiVideo->eChannelChangeMode;
            break;

            default:
                hdiStatus = PARAMETER_ERROR;
                break;
        }

        if(OK != hdiStatus)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "video decoder is already stopped", decoder));
            break;
        }

        if(pDecoder->bIsDecoding == TRUE)
        {
            hdiStatus = Video_StopDecoder(pDecoder, eChannelChangeMode);
        }
        else
        {
            DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "video decoder is already stopped", decoder));
        }

        if(pDecoder->videoStatus.state != VIDEO_STOPPED)
        {
            HDI_PL_VIDEO_STATUS_CHANGED_XT stStatusChange;

            stStatusChange.video_state.state    = VIDEO_STOPPED;
            stStatusChange.change_mask          = HDI_StateChange_eRunState;
            stStatusChange.xconnection          = pDecoder->xconn;

            DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "New STATE: %s", "VIDEO_STOPPED"));

            OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT, &stStatusChange, sizeof(stStatusChange));
        }
        pDecoder->bIsStarted = FALSE;

        memset(&pDecoder->videoStatus, 0xFF, sizeof(VIDEO_STATUS));
        pDecoder->videoStatus.state = VIDEO_STOPPED;

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetDefaultStopModeXt(VIDEO_STOP_MODES default_stop_mode)
{
    HDI_STATUS                              hdiStatus = OK;
    NEXUS_Error                             rc;
    VIDEO_Decoder                           *pDecoder;
    NEXUS_VideoDecoderSettings              decoderSettings;
    NEXUS_VideoDecoder_ChannelChangeMode    eChannelChangeMode;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "default_stop_mode %d", default_stop_mode));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        switch(default_stop_mode)
        {
            case FZ_FRAME:
                eChannelChangeMode = NEXUS_VideoDecoder_ChannelChangeMode_eHoldUntilTsmLock;
            break;

            case FZ_BLACK:
                eChannelChangeMode = NEXUS_VideoDecoder_ChannelChangeMode_eMute;
            break;

            default:
                eChannelChangeMode = 0;
                hdiStatus = PARAMETER_ERROR;
            break;
        }

        if((hdiStatus == OK) && (pHdiVideo->eChannelChangeMode != eChannelChangeMode))
        {
            /* We need to set the stop mode now so that it's available if/when the CDB goes empty */
            pDecoder = &(pHdiVideo->decoder[pHdiVideo->currentDevice]);

            NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);

            decoderSettings.channelChangeMode = eChannelChangeMode;

            if(NEXUS_SUCCESS != (rc = NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings)))
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
                hdiStatus = NOT_OK;
                break;
            }
            pHdiVideo->eChannelChangeMode = eChannelChangeMode;
        }
    }
    while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIGetVideoStatusXt(DEVICE_NO decoder, VIDEO_STATUS * v_status_p)
{
    HDI_STATUS      hdiStatus = OK;
    VIDEO_STATUS    stVideoStatus;
    VIDEO_Decoder   *pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld", decoder));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d is not enabled", decoder));
            break;
        }

        if(v_status_p == NULL)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Out param v_status_p is NULL"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(OK != (hdiStatus = Video_GetVideoStatus(pDecoder, &stVideoStatus)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "get video status is failed"));
            break;
        }
        *v_status_p = stVideoStatus;

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetAllowedLineStandards(BOOLEAN allow_625, BOOLEAN allow_525)
{
    HDI_STATUS status = OK;

    return status;
}

HDI_STATUS HDISetInputVideoWindowXt(DEVICE_NO decoder, USHORT pan_horz, USHORT pan_vert, USHORT width, USHORT height)
{
    NEXUS_Rect      rect;
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        /* Validate the parameters */
        if(((pan_horz + width) > HDI_MAX_WINDOW_SCALE) || ((pan_vert + height) > HDI_MAX_WINDOW_SCALE))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        pDecoder = &(pHdiVideo->decoder[decoder]);

        /* With NEXUS, source clipping is handling by changing the scaler output,
           so map the clipping coordinates into the coordinate space of the display
        */
        rect.x      = pHdiVideo->videoWidth * pan_horz / HDI_MAX_WINDOW_SCALE;
        rect.y      = pHdiVideo->videoHeight * pan_vert / HDI_MAX_WINDOW_SCALE;
        rect.width  = pHdiVideo->videoWidth * width / HDI_MAX_WINDOW_SCALE;
        rect.height = pHdiVideo->videoHeight * height / HDI_MAX_WINDOW_SCALE;

        rect.x      = pan_horz;
        rect.y      = pan_vert;
        rect.width  = width;
        rect.height = height;

        pDecoder->input         = rect;
        pDecoder->bInputIsSet   = TRUE;

        if(pDecoder->bInputEnabled)
        {
            NEXUS_Error                    rc;
            NEXUS_SurfaceClientSettings    windowSettings;

            NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);

            if(pDecoder->bOutputEnabled)
            {
                Video_CheckInputScale(&rect, &windowSettings.composition.position);
            }
            else
            {
                NEXUS_Rect outRect = {0, 0, pHdiVideo->videoWidth, pHdiVideo->videoHeight};
                Video_CheckInputScale(&rect, &outRect);
            }
            windowSettings.composition.clipRect = rect;

            if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                        &windowSettings)))
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
                hdiStatus = NOT_OK;
                break;
            }
        }

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetOutputVideoWindowXt(DEVICE_NO decoder, USHORT x, USHORT y, USHORT width, USHORT height)
{
    NEXUS_Rect      rect;
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(width % 2)
        {
            width += 1;
        }

        if(height % 2)
        {
            height += 1;
        }

        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        /* Validate the parameters */
        if(((x + width) > pHdiVideo->videoWidth) || ((y + height) > pHdiVideo->videoHeight))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        pDecoder = &(pHdiVideo->decoder[decoder]);

        /* Set to full screen if width and height are 0 */
        if((width == 0) && height == 0)
        {
            x       = 0;
            y       = 0;
            width   = pHdiVideo->videoWidth;
            height  = pHdiVideo->videoHeight;
        }

        rect.x      = x;
        rect.y      = y;
        rect.width  = width;
        rect.height = height;

        pDecoder->output        = rect;
        pDecoder->bOutputIsSet  = TRUE;

        if(pDecoder->bOutputEnabled)
        {
            NEXUS_Error                    rc;
            NEXUS_SurfaceClientSettings    windowSettings;

            NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);

            /* If the input video window is enabled, we need to check the scale factor when
               the output window changes. This may cause a change in the input window !
            */
            if(pDecoder->bInputEnabled)
            {
                Video_CheckInputScale(&windowSettings.composition.clipRect, &rect);
            }
            windowSettings.composition.position = rect;

            if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                        &windowSettings)))
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
                hdiStatus = NOT_OK;
                break;
            }
        }
    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIMoveOutputVideoWindowXt(DEVICE_NO decoder, USHORT x, USHORT y, USHORT width, USHORT height, USHORT steps)
{
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        if((steps == 0) || ((x + width) > pHdiVideo->videoWidth) || ((y + height) > pHdiVideo->videoHeight))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        /* Set to full screen if width and height are 0 */
        if((width == 0) && (height == 0))
        {
            x       = 0;
            y       = 0;
            width   = pHdiVideo->videoWidth;
            height  = pHdiVideo->videoHeight;
        }

        pDecoder->bOutputIsSet = TRUE;

        if(pDecoder->bOutputEnabled == FALSE)
        {
            /* If output isn't enabled, save rect info*/
            pDecoder->output.x      = x;
            pDecoder->output.y      = y;
            pDecoder->output.width  = width;
            pDecoder->output.height = height;
            break;
        }

        {
            int         i;
            NEXUS_Rect  sOutput;
            int32_t     diffArray[4],
                        adjArray[4],
                        ref;

            /* This algorithm doesn't do anything to minimize the rounding errors. That means
               certain step sizes will produce a "jump" on the last step since we guarantee
               our final destination. Before I spend time and CPU cycles putting together
               something better, find out if it's really necessary...
            */
            int32_t x_step;
            int32_t y_step;
            int32_t w_step;
            int32_t h_step;

            int8_t  x_dir;
            int8_t  y_dir;
            int8_t  w_sizing;
            int8_t  h_sizing;

            /* The logic from here to XYZ is to take care of the fact that step
               size may be under 1 in some cases so we will adjust the # of steps
               so that the step size is at least 1 for all the 4 variables (x,y,w,h)
            */
            diffArray[0] = abs((int32_t)x - (int32_t)pDecoder->output.x);
            diffArray[1] = abs((int32_t)y - (int32_t)pDecoder->output.y);
            diffArray[2] = abs((int32_t)(x+width) - (int32_t)(pDecoder->output.x+pDecoder->output.width));
            diffArray[3] = abs((int32_t)(y+height) - (int32_t)(pDecoder->output.y+pDecoder->output.height));

            ref = 0x7fffffff;
            for(i = 0; i < 4; i++)
            {
                /* Only use the diff. if there is actually a diff. */
                if((diffArray[i] != 0) && (diffArray[i] < ref))
                {
                    ref = diffArray[i];
                }
            }

            if(ref < steps)
            {
                /* This means that step size is going to be below 1 */
                /* Adjust # of steps to this difference */
                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "# of steps adjusted from %d to %d", steps, ref));
                steps = ref;
            }

            /* XYZ */

            /* We are going to make some first order adjustments for taking care of
               the rounding issues. e.g. If we need to move 350 pixels in 100 steps
               we will have a step size of 3 and at the end of 100 steps it will
               leave us with an error of 50 pixels. We cure this by adding a pixel
               every so often to take us close to the final goal. Note that this
               is a first order adjustment only and we will still have some rounding error.
            */
            for(i = 0; i < 4; i++)
            {
                adjArray[i] = 0x7fffffff;
                /* Only do this if there is actually a diff. */
                if((diffArray[i] != 0) && ((diffArray[i] % steps) != 0))
                {
                    /* e.g
                    diffArray[0] = 350 pixels., steps = 100;
                    adjArray[0] = 2. Means every two steps
                    we should add a pixel so we get a smooth move
                    */
                    adjArray[i] = (steps / (diffArray[i] % steps)) + 1;
                    if(adjArray[i])
                    {
                        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Adj[%d] = %d", i, adjArray[i]));
                    }
                }
            }

            x_step = ((int32_t)x - (int32_t)pDecoder->output.x) / steps;
            y_step = ((int32_t)y - (int32_t)pDecoder->output.y) / steps;
            w_step = ((int32_t)width - (int32_t)pDecoder->output.width) / steps;
            h_step = ((int32_t)height - (int32_t)pDecoder->output.height) / steps;

            x_dir       = (pDecoder->output.x>x)? -1: 1; /* -1: window moving toward left; 1: toward right */
            y_dir       = (pDecoder->output.y>y)? -1: 1;
            w_sizing    = (pDecoder->output.width>width)? -1:1; /* -1: getting smaller; 1: getting bigger */
            h_sizing    = (pDecoder->output.height>height)? -1:1;

            /* Start from previous window */
            sOutput = pDecoder->output;

            for(i = 0; i < steps; i++)
            {
                /* Rounding errors could cause us to not hit our target. Look for the last step and correct here */
                if (i == (steps - 1))
                {
                    sOutput.x        = x;
                    sOutput.y          = y;
                    sOutput.width    = width;
                    sOutput.height    = height;
                }
                else
                {
                    /* Add step and other corrections as appropriate */
                    sOutput.x = sOutput.x + x_step;
                    if(((i + 1) % adjArray[0]) == 0)
                    {
                        sOutput.x = sOutput.x + (1 * x_dir);
                    }

                    sOutput.y = sOutput.y + y_step;
                    if(((i + 1) % adjArray[1]) == 0)
                    {
                        sOutput.y = sOutput.y + (1 * y_dir);
                    }

                    sOutput.width = sOutput.width + w_step;
                    if(((i + 1) % adjArray[2]) == 0)
                    {
                        sOutput.width = sOutput.width + (1 * w_sizing);
                    }

                    sOutput.height = sOutput.height + h_step;
                    if(((i + 1) % adjArray[3]) == 0)
                    {
                        sOutput.height = sOutput.height + (1 * h_sizing);
                    }
                }

                if(x_dir > 0)
                {
                    /* moving toward right, check ">" */
                    if(sOutput.x>((int32_t)x))
                    {
                        sOutput.x = x;
                    }
                }
                else
                {
                    /* moving toward left, check "<" */
                    if(sOutput.x<((int32_t)x))
                    {
                        sOutput.x = x;
                    }
                }

                if(y_dir > 0)
                {
                    /* moving toward down, check ">" */
                    if(sOutput.y>((int32_t)y))
                    {
                        sOutput.y = y;
                    }
                }
                else
                {
                    /* moving toward top, check "<" */
                    if(sOutput.y<((int32_t)y))
                    {
                        sOutput.y = y;
                    }
                }

                if(w_sizing > 0)
                {
                    if(sOutput.width>width)
                    {
                        sOutput.width = width;
                    }
                }
                else
                {
                    if(sOutput.width<width)
                    {
                        sOutput.width = width;
                    }
                }

                if(h_sizing > 0)
                {
                    if(sOutput.height>height)
                    {
                        sOutput.height = height;
                    }
                }
                else
                {
                    if(sOutput.height<height)
                    {
                        sOutput.height = height;
                    }
                }

                /* One more boundary check. Due to rounding errors, we may be okay
                   looking at the individual components, but we may have exceeded the max
                */
                if((sOutput.x + sOutput.width) > pHdiVideo->videoWidth)
                {
                    /* Backoff the width in the opposite direction */
                    sOutput.width -= ((sOutput.x + sOutput.width) - pHdiVideo->videoWidth);
                }

                if((sOutput.y + sOutput.height) > pHdiVideo->videoHeight)
                {
                    /* Backoff the width in the opposite direction */
                    sOutput.height -= ((sOutput.y + sOutput.height) - pHdiVideo->videoHeight);
                }

                {
                    NEXUS_Error                 rc;
                    NEXUS_SurfaceClientSettings windowSettings;

                    NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);
                    windowSettings.composition.position = sOutput;

                    if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                                &windowSettings)))
                    {
                        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
                        hdiStatus = NOT_OK;
                        break;
                    }
                }

                if(NOT_OK != hdiStatus)
                {
                    break;
                }

                if((sOutput.x == x) && (sOutput.y == y) && (sOutput.width == width) && (sOutput.height == height))
                {
                    break;
                }
            }

            pDecoder->output = sOutput;
        }
    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIEnableIOVideoWindowsXt(DEVICE_NO decoder, BOOLEAN input_enable, BOOLEAN output_enable)
{
    NEXUS_Error                 rc;
    HDI_STATUS                  hdiStatus = OK;
    NEXUS_Rect                  outputRect;
    NEXUS_Rect                  inputRect;
    VIDEO_Decoder               *pDecoder;
    BOOLEAN                     bInputChanged   = false;
    BOOLEAN                     bOutputChanged  = false;
    NEXUS_SurfaceClientSettings windowSettings;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, in %d, out %d", decoder, input_enable, output_enable));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        if(((input_enable != TRUE) && (input_enable != FALSE)) || ((output_enable != TRUE) && (output_enable != FALSE)))
        {
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(input_enable && (pDecoder->bInputIsSet == FALSE))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_INPUT_WINDOW"));
            hdiStatus = NO_INPUT_WINDOW;
            break;
        }

        if(output_enable && (pDecoder->bOutputIsSet == FALSE))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_OUTPUT_WINDOW"));
            hdiStatus = NO_OUTPUT_WINDOW;
            break;
        }

        if (pDecoder->bInputEnabled != input_enable)
        {
            if(input_enable)
            {
                inputRect = pDecoder->input;
            }
            else
            {
                inputRect.x         = 0;
                inputRect.y         = 0;
                inputRect.width     = 0;
                inputRect.height    = 0;
            }
            bInputChanged = true;
        }

        /* See if the output window has changed */
        if(pDecoder->bOutputEnabled != output_enable)
        {
            if(output_enable)
            {
                outputRect = pDecoder->output;
            }
            else
            {
                outputRect.x        = 0;
                outputRect.y        = 0;
                outputRect.width    = pHdiVideo->videoWidth;
                outputRect.height   = pHdiVideo->videoHeight;
            }
            bOutputChanged = true;
        }

        /* Store our new settings */
        pDecoder->bInputEnabled     = input_enable;
        pDecoder->bOutputEnabled    = output_enable;

        if(bInputChanged || bOutputChanged)
        {
            NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);

            if(input_enable)
            {
                if(bOutputChanged)
                {
                    Video_CheckInputScale(&inputRect, &outputRect);
                }
                else
                {
                    NEXUS_Rect rect = {0, 0, pHdiVideo->videoWidth, pHdiVideo->videoHeight};
                    Video_CheckInputScale(&inputRect, &rect);
                }
            }

            if(bInputChanged)
            {
                windowSettings.composition.clipRect = inputRect;
            }

            if(bOutputChanged)
            {
                windowSettings.composition.position = outputRect;
            }

            if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                        &windowSettings)))
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
                hdiStatus = NOT_OK;
                break;
            }
        }
    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetTVAspectRatioXt(DEVICE_NO decoder, TV_ASPECT_RATIOS TV_display)
{
    NEXUS_Error                 rc;
    HDI_STATUS                  hdiStatus = OK;
    VIDEO_Decoder               *pDecoder;
    NxClient_DisplaySettings    displaySettings;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, TV_display %d", decoder, TV_display));

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(pDecoder->tvAspectRatio == TV_display)
        {
            hdiStatus = OK;
            DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "already in the same format current %d, received %d", pDecoder->tvAspectRatio, TV_display));
        }

        NxClient_GetDisplaySettings(&displaySettings);

        switch(TV_display)
        {
            case TV_4_3:
                displaySettings.aspectRatio = NEXUS_DisplayAspectRatio_e4x3;
            break;

            case TV_16_9:
                displaySettings.aspectRatio = NEXUS_DisplayAspectRatio_e16x9;
            break;

            case TV_ALL_RATIOS:
                displaySettings.aspectRatio = NEXUS_DisplayAspectRatio_eAuto;
            break;

            default:
                hdiStatus = PARAMETER_ERROR;
        }

        if(OK != hdiStatus)
        {
            break;
        }

        if(NEXUS_SUCCESS != (rc = NxClient_SetDisplaySettings(&displaySettings)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NxClient_SetDisplaySettings error %d", pDecoder->tvAspectRatio, rc));
            hdiStatus = NOT_OK;
            break;
        }
        pDecoder->tvAspectRatio = TV_display;

        Video_SetAspectCorrectionMode(pDecoder);

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIEnableLetterboxModeXt(DEVICE_NO decoder, BOOLEAN letterbox_mode)
{
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d is not enabled", decoder));
            break;
        }

        if((letterbox_mode != TRUE) && (letterbox_mode != FALSE))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(pDecoder->bLetterboxEnabled == letterbox_mode)
        {
            DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "No change in settings"));
        }

        pDecoder->bLetterboxEnabled = letterbox_mode;

        Video_SetAspectCorrectionMode(pDecoder);

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIEnablePillarBoxModeXt(DEVICE_NO decoder, BOOLEAN pillarbox_mode)
{
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, pillarbox_mode %d", decoder, pillarbox_mode));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d is not enabled", decoder));
            break;
        }

        if((pillarbox_mode != TRUE) && (pillarbox_mode != FALSE))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(pDecoder->bPillarboxEnabled == pillarbox_mode)
        {
            /* Nothing to do */
            DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "No change in settings"));
            break;
        }
        pDecoder->bPillarboxEnabled = pillarbox_mode;

        Video_SetAspectCorrectionMode(pDecoder);

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetManualPanXt(DEVICE_NO decoder, UBYTE pan)
{
    HDI_STATUS hdiStatus = OK;
    VIDEO_Decoder * pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, pan %d", decoder, pan));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d is not enabled", decoder));
            break;
        }

        /* The pan value is a percentage from 0-100:
           0 - start at the left edge of the 16:9 content
           50 - center the 4:3 window in the middle of the 16:9 content (i.e. zoom)
           100 - 4:3 window ends at the right edge of the 16:9 content
        */
        if(pan > 100)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        pDecoder = &(pHdiVideo->decoder[decoder]);
        /* translate to vertical pan values... */

        /*Always save params*/
        pDecoder->ManualPanValue    = pan;
        pDecoder->bManualPanSet     = TRUE;

        Video_SetAspectCorrectionMode(pDecoder);

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIEnableManualPanningXt(DEVICE_NO decoder, BOOLEAN manual_pan)
{
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, pan %d", decoder, manual_pan));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d is not enabled", decoder));
            break;
        }

        if((manual_pan != TRUE) && (manual_pan != FALSE))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(pDecoder->bManualPanSet == FALSE)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_PAN_VALUE"));
            hdiStatus = NO_PAN_VALUE;
            break;
        }
        pDecoder->bManualPanEnabled = manual_pan;

        Video_SetAspectCorrectionMode(pDecoder);

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetVideoPlaneFadeXt(DEVICE_NO decoder, UBYTE video_transparency)
{
    /* ayappanc TBD depricated ???? */
    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, decoder %ld, trans 0x%X", decoder, video_transparency));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIEnableFrameTick(BOOLEAN frame_tick_enabled)
{
    /* ayappanc TBD depricated ???? */
    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, frame_tick_enabled %d", frame_tick_enabled));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetBackgroundXt(DEVICE_NO decoder, YUV_COLOUR * colour_p)
{
    unsigned                    argb;
    unsigned                    ayuv;
    HDI_STATUS                  hdiStatus = OK;
    NEXUS_Error                 rc;
    NxClient_DisplaySettings    displaySettings;

    //TODO
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %d, y %d, u %d, v %d", decoder, colour_p->y, colour_p->u, colour_p->v));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    if(colour_p == NULL)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

#if 0
    /* We want to print the color value, but we need to make sure we don't have a NULL pointer first */
    ayuv = BPXL_MAKE_PIXEL(BPXL_eA8_Y8_Cb8_Cr8, 0, colour_p->y, colour_p->u, colour_p->v);
    BPXL_ConvertPixel_YCbCrtoRGB(BPXL_eA8_R8_G8_B8, BPXL_eA8_Y8_Cb8_Cr8, ayuv, 0, 0xff, &argb);
#else
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %d, y %d, u %d, v %d - TO BE SOLVED", decoder, colour_p->y, colour_p->u, colour_p->v));
#endif

    NxClient_GetDisplaySettings(&displaySettings);
    displaySettings.backgroundColor = argb;

    if(NEXUS_SUCCESS != (rc = NxClient_SetDisplaySettings(&displaySettings)))
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NxClient_SetDisplaySettings error %d", rc));
        hdiStatus = NOT_OK;
        goto errComplete;
    }

errComplete:
    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetVideoStandard(VIDEO_STANDARDS standard)
{
    HDI_STATUS                  hdiStatus = OK;
    NxClient_DisplaySettings    displaySettings;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    NxClient_GetDisplaySettings(&displaySettings);

    switch(standard)
    {
        case CS_PAL_BG: displaySettings.format = NEXUS_VideoFormat_ePal;    break;
        case CS_PAL_I:  displaySettings.format = NEXUS_VideoFormat_ePalI;   break;
        case CS_PAL_N:  displaySettings.format = NEXUS_VideoFormat_ePalN;   break;
        case CS_SECAM:  displaySettings.format = NEXUS_VideoFormat_eSecam;  break;
        case CS_NTSC_M: displaySettings.format = NEXUS_VideoFormat_eNtsc;   break;
        case CS_PAL_M:  displaySettings.format = NEXUS_VideoFormat_ePalM;   break;
        case CS_PAL_DK: displaySettings.format = NEXUS_VideoFormat_ePalDK1; break;
        case CS_PAL_H:  displaySettings.format = NEXUS_VideoFormat_ePalH;   break;
        case CS_NTSC_625:
        case CS_SECAM_M:
        case CS_PAL_525:
        default:
            hdiStatus = HARDWARE_RESTRICTION;
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HARDWARE_RESTRICTION"));
        break;
    }

    if(OK == hdiStatus)
    {
        NxClient_SetDisplaySettings(&displaySettings);
    }
    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetAnalogueCopyProtectionXt(DEVICE_NO decoder, AV_PORT port, ANTI_TAPING_PARAMS *anti_taping_p)
{
    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, decoder %ld", decoder));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIPreventTapingXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN taping_prevented)
{
    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, decoder %ld", decoder));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetTeletextMode(TTXT_MODES ttxt_mode)
{
    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, ttxt_mode %ld", ttxt_mode));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIEnableVideoUserDataXt(DEVICE_NO decoder, VIDEO_USER_DATA user_field, BOOLEAN pict_coding_ext)
{
    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, decoder %ld", decoder));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDIDisableVideoUserDataXt(DEVICE_NO decoder, VIDEO_USER_DATA user_field)
{
    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, decoder %ld", decoder));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS HDISetVBIXt(DEVICE_NO decoder, AV_PORT port, HDI_VBI_DATA *vbi_data_p)
{
    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, decoder %ld", decoder));
    return FEATURE_NOT_SUPPORTED;
}

HDI_STATUS BCMVIDEO_SetOperatingMode(OPERATING_MODES mode)
{
    NEXUS_Error     nerr;
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "mode %d", mode));
    return FEATURE_NOT_IMPLEMENTED;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(pHdiVideo->operatingMode == mode)
        {
            break;
        }
        pDecoder = &(pHdiVideo->decoder[pHdiVideo->currentDevice]);

        switch(mode)
        {
            case NORMAL_MODE:
            {
                if((pDecoder->bIsStarted == TRUE) && (pDecoder->bIsDecoding == FALSE))
                {
                    Video_StartDecoder(pDecoder);
                }

                if(pDecoder->bVideoPlaneEnabled == TRUE)
                {
                    NEXUS_SurfaceClientSettings stHdVideoSurfaceClientsettings;

                    NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &stHdVideoSurfaceClientsettings);

                    stHdVideoSurfaceClientsettings.composition.visible = 1;

                    if(NEXUS_SUCCESS != (nerr = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                                &stHdVideoSurfaceClientsettings)))
                    {
                        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", nerr));
                        hdiStatus = NOT_OK;
                        break;
                    }
                }
            }
            break;

            case STANDBY_MODE:
            {
                NEXUS_SurfaceClientSettings stHdVideoSurfaceClientsettings;

                NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &stHdVideoSurfaceClientsettings);

                stHdVideoSurfaceClientsettings.composition.visible = 0;

                if(NEXUS_SUCCESS != (nerr = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                            &stHdVideoSurfaceClientsettings)))
                {
                    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", nerr));
                    hdiStatus = NOT_OK;
                    break;
                }

                if(pDecoder->bIsDecoding)
                {
                    Video_StopDecoder(pDecoder, NEXUS_VideoDecoder_ChannelChangeMode_eMute);
                }
            }
            break;
        }
        pHdiVideo->operatingMode = mode;
    }
    while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return OK;
}

HDI_STATUS BCMVIDEO_IsValidAVDevice(DEVICE_NO decoder)
{
    if(decoder >= BSPCFG_MAX_NUMBER_DECODER)
    {
        return PARAMETER_ERROR;
    }
    return OK;
}

HDI_STATUS BCMVIDEO_IsEnabledAVDevice(DEVICE_NO decoder)
{
    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        return PARAMETER_ERROR;
    }

    if (pHdiVideo->decoder[decoder].bIsEnabled == FALSE)
    {
        return NOT_OK;
    }
    return OK;
}

bool VIDEO_IsDecoderStarted(DEVICE_NO decoder)
{
    return pHdiVideo->decoder[decoder].bIsStarted;
}

static HDI_STATUS Video_StartDecoder(VIDEO_Decoder *pDecoder)
{
    NEXUS_Error                             rerror;
    HDI_STATUS                              hdiStatus = OK;
    DEMUX_DemuxStatus                       demuxStatus;
    NEXUS_VideoDecoderSettings              decoderSettings;
    NEXUS_SimpleVideoDecoderStartSettings   videoProgram;

    do
    {
        DEMUX_GetDemuxStatus(pDecoder->xconn, &demuxStatus);

        if(demuxStatus.videoPidChannel == NULL)
        {
            DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "videoPidChannel is NULL"));
            hdiStatus = NO_PID;
            break;
        }

        NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);
        decoderSettings.channelChangeMode = NEXUS_VideoDecoder_ChannelChangeMode_eMute;
        NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings);

        NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&videoProgram);

        videoProgram.settings.codec         = demuxStatus.videoCodec;
        videoProgram.settings.pidChannel    = demuxStatus.videoPidChannel;
        //videoProgram.settings.stcChannel    = demuxStatus.stcChannel;

        if(demuxStatus.videoCodec == NEXUS_VideoCodec_eH265)
        {
            videoProgram.maxWidth   = 3840;
            videoProgram.maxHeight  = 2160;
        }
        else
        {
            videoProgram.maxWidth   = 1920;
            videoProgram.maxHeight  = 1080;
        }
        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "codec %d, pidChannel 0x%X, stcChannel 0x%X, W %d, H %d",
                                videoProgram.settings.codec,
                                videoProgram.settings.pidChannel,
                                videoProgram.settings.stcChannel,
                                videoProgram.maxWidth,
                                videoProgram.maxHeight));

        if(NEXUS_SUCCESS != (rerror = NEXUS_SimpleVideoDecoder_SetStcChannel(pDecoder->hDecoder, demuxStatus.stcChannel)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rerror %d", rerror));
            hdiStatus = NOT_OK;
            break;
        }

        if(NEXUS_SUCCESS != (rerror = NEXUS_SimpleVideoDecoder_Start(pDecoder->hDecoder, &videoProgram)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rerror %d", rerror));
            hdiStatus = NOT_OK;
            break;
        }
        pDecoder->bIsDecoding = TRUE;

    }while(0);

    return hdiStatus;
}

static HDI_STATUS Video_StopDecoder(VIDEO_Decoder * pDecoder, NEXUS_VideoDecoder_ChannelChangeMode channelChangeMode)
{
    HDI_STATUS                    hdiStatus = OK;
    NEXUS_VideoDecoderSettings    decoderSettings;

    NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);

    if(decoderSettings.channelChangeMode != channelChangeMode)
    {
        decoderSettings.channelChangeMode = channelChangeMode;
        NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings);
    }
    NEXUS_SimpleVideoDecoder_Stop(pDecoder->hDecoder);

    pDecoder->bIsDecoding           = FALSE;
    pDecoder->bIsStalled            = FALSE;
    pDecoder->stuckCount            = 0;
    pDecoder->numDecodedPictures    = 0;

    return hdiStatus;
}

static HDI_STATUS Video_CompareVideoStatus(VIDEO_STATUS * pOldStatus, VIDEO_STATUS * pNewStatus, USHORT * pChangeMask)
{
    HDI_STATUS  hdiStatus = OK;
    const char  *asFrameRateString[] =
    {
        "25HZ",
        "50HZ",
        "30HZ",
        "60HZ",
        "29.97HZ",
        "59.94HZ",
        "24HZ",
        "25PHZ",
        "50PHZ",
        "30PHZ",
        "60PHZ",
        "29.97PHZ",
        "59.94PHZ",
        "23.976PHZ",
    };

    //BDBG_MSG(("------> Video State Change Detected <------"));

    *pChangeMask = 0;

    if (pNewStatus->state != pOldStatus->state)
    {
        const char *videostate[] = {"VIDEO_RUNNING", "VIDEO_STOPPED", "VIDEO_ERROR"};
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Old STATE: %s, New STATE: %s", videostate[pOldStatus->state], videostate[pNewStatus->state]));

        *pChangeMask |= HDI_StateChange_eRunState;
    }

    /* Should we only check if the state is RUNNING? For now, do everything */
    if(pNewStatus->frame_rate != pOldStatus->frame_rate)
    {
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "New FRATE: %s", asFrameRateString[pNewStatus->frame_rate]));
        *pChangeMask |= HDI_StateChange_eFrameRate;
    }

    if(pNewStatus->horz_size != pOldStatus->horz_size)
    {
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "New HSIZE: %d", pNewStatus->horz_size));
        *pChangeMask |= HDI_StateChange_eHorzSize;
    }

    if(pNewStatus->vert_size != pOldStatus->vert_size)
    {
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "New VSIZE: %d", pNewStatus->vert_size));
        *pChangeMask |= HDI_StateChange_eVertSize;
    }
    if (pNewStatus->pel_aspect_ratio != pOldStatus->pel_aspect_ratio)
    {
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "New ASPCT: %s", (pNewStatus->pel_aspect_ratio == AR16_9)?"16:9":"4:3"));
        *pChangeMask |= HDI_StateChange_eAspect;
    }

    if (*pChangeMask == 0)
    {
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "StateChange called but no changes found"));
    }
    return hdiStatus;
}

static HDI_STATUS Video_GetVideoStatus(VIDEO_Decoder * pDecoder, VIDEO_STATUS *pVideoStatus)
{
    HDI_STATUS                              hdiStatus = OK;
    NEXUS_VideoDecoderStreamInformation     vidoeStreamInformation;

    /* Clear out the structure before we start filling it in */
    memset(pVideoStatus, 0x00, sizeof(VIDEO_STATUS));

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pDecoder->bIsStarted %d", pDecoder->bIsStarted));

    NEXUS_SimpleVideoDecoder_GetStreamInformation(pDecoder->hDecoder, &vidoeStreamInformation);

    if(pDecoder->bIsStarted == false)
    {
        pVideoStatus->state = VIDEO_STOPPED;
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "VIDEO_STOPPED"));
        return OK;
    }

    /* Decoder is locked. Set the state and move on */
    pVideoStatus->state = VIDEO_RUNNING;

    pVideoStatus->horz_size = vidoeStreamInformation.sourceHorizontalSize;
    pVideoStatus->vert_size = vidoeStreamInformation.sourceVerticalSize;

    /* App doesn't like the fact some streams report 1088 */
    if(pVideoStatus->vert_size == 1088)
    {
        pVideoStatus->vert_size = 1080;
    }

    /* Handle the aspect ratio */
    switch (vidoeStreamInformation.aspectRatio)
    {
        case NEXUS_AspectRatio_eUnknown:
        case NEXUS_AspectRatio_e4x3:
            pVideoStatus->pel_aspect_ratio = AR4_3;
        break;

        /* Square pixel format indicates 1:1 pixel relationship. For
        1280x720 & 1920x1080, this is 16x9 aspect ratio. For 480i/p or
        576i/p, this is 4x3.
        */
        case NEXUS_AspectRatio_eSquarePixel:
        {
            pVideoStatus->pel_aspect_ratio = AR4_3;
            if (pVideoStatus->vert_size > LINE_MODE_625_SIZE)
            {
                pVideoStatus->pel_aspect_ratio = AR16_9;
            }
        }
        break;

        /* Judge Anamorphic and 15:9 as 16:9*/
        case NEXUS_AspectRatio_e221x1:         /* 2.21:1 */
        case NEXUS_AspectRatio_e15x9:          /* 15:9 */
            DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Look into if this ARC[ARC : %d] can be a 16X9", vidoeStreamInformation.aspectRatio));
        case NEXUS_AspectRatio_e16x9:
            pVideoStatus->pel_aspect_ratio = AR16_9;
           break;

        case NEXUS_AspectRatio_eSar:
        {
            /*To avoid Crash when sampleAspectRatioY is 0 or displayVerticalSize is 0*/
            if (vidoeStreamInformation.sampleAspectRatioY != 0 && vidoeStreamInformation.sourceVerticalSize != 0)
            {
                uint32_t PixelAspectRatio     = 0;
                uint32_t SizeAspectRatio    = 0;
                uint32_t SourceAspectRatio    = 0;
                /*    SourceAspectRatio = PixelAspectRatio*SizeAspectRatio
                    PixelAspectRatio can get from sampleAspectRatioX/sampleAspectRatioY.
                    SizeAspectRatio can get from displayHorizontalSize/displayVerticalSize*/

                /*To avoid float number, mutiply 100 for X and displayHorizontalSize*/
                PixelAspectRatio    = (vidoeStreamInformation.sampleAspectRatioX * 100) / vidoeStreamInformation.sampleAspectRatioY;
                SizeAspectRatio     = (vidoeStreamInformation.sourceHorizontalSize * 100) / vidoeStreamInformation.sourceVerticalSize;
                SourceAspectRatio   = (PixelAspectRatio*SizeAspectRatio + 50) / 100;

                if(SourceAspectRatio > THRESHOLD_ARC_4_3_16_9)
                {
                    pVideoStatus->pel_aspect_ratio = AR16_9;
                }
                else
                {
                    pVideoStatus->pel_aspect_ratio = AR4_3;
                }
                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NEXUS_AspectRatio_eSar Ratio: %d : %d", vidoeStreamInformation.sampleAspectRatioX, vidoeStreamInformation.sampleAspectRatioY));
                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NEXUS_AspectRatio_eSar Ratio: %d", SourceAspectRatio));
            }
            else
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "StreamInformation is not correct."));
            }
        }
        break;

        default:
        {
            /* Will we ever see any of the other ratios? */
            pVideoStatus->state = VIDEO_ERROR;
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unhandled aspect ratio: %d", vidoeStreamInformation.aspectRatio));
        }
        break;
    }

    {
        /* Look-up table for the frame rates. Map a value returned by the decoder to something
           that HDI is looking for. For unknown or invalid decoder values, pick 29.97 -- HDI doesn't
           give us a value for "I don't know"

           We also need to look at the progressive flag in order to map the
           correct HDI rate.
        */
        const FRAME_RATES frameRateTable[] = {FR_29_97HZ, FR_24, FR_24, FR_25HZ, FR_29_97HZ, FR_30HZ, FR_50HZ, FR_59_94HZ, FR_60HZ};
        const FRAME_RATES frameRateTableProgressive[] = {FR_29_97PHZ, FR_23_976PHZ, FR_24, FR_25PHZ, FR_29_97PHZ, FR_30PHZ, FR_50PHZ, FR_59_94PHZ, FR_60PHZ};

        if (vidoeStreamInformation.frameRate >= NEXUS_VideoFrameRate_eMax)
        {
            vidoeStreamInformation.frameRate = NEXUS_VideoFrameRate_eUnknown;
        }

        if (vidoeStreamInformation.streamProgressive)
        {
            pVideoStatus->frame_rate = frameRateTableProgressive[vidoeStreamInformation.frameRate];
        }
        else
        {
            pVideoStatus->frame_rate = frameRateTable[vidoeStreamInformation.frameRate];
        }
    }
    return hdiStatus;
}

static void Video_SourceChanged_Callback(void *context, int param)
{
    HDI_STATUS      hdiStatus;
    video_update_pl st_video_update_pl;

    if(context == NULL)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received param is NULL"));
        return;
    }

    st_video_update_pl.enable_decoder_count = param;
    st_video_update_pl.pst_decoder          = (VIDEO_Decoder *)context;

    if(OK != (hdiStatus = OSQPostPayload(video_update_ev_queue, VIDEO_SOURCE_CHANGED_EVENT, &st_video_update_pl, sizeof(video_update_pl))))
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context 0x%X, param %d status %d", context, param, hdiStatus));
    }
    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Video_SourceChanged_Callback"));
}

static void Video_Monitor_DataFlow(VIDEO_Decoder *pDecoder)
{
    VIDEO_STATE                 newState        = VIDEO_RUNNING;
    BOOLEAN                     bStateChanged   = FALSE;
    NEXUS_VideoDecoderStatus    decoderStatus;
    NEXUS_VideoDecoderSettings  decoderSettings;

    if(pDecoder->bIsStarted == FALSE)
    {
        goto noErrComplete;
    }

    if(pDecoder->bIsDecoding == FALSE)
    {
        pDecoder->stuckCount = 0;
        goto preStallComplete;
    }

    NEXUS_SimpleVideoDecoder_GetStatus(pDecoder->hDecoder, &decoderStatus);

    if(pDecoder->bIsStalled)
    {
        if(pDecoder->numDecodedPictures != decoderStatus.numDecoded)
        {
            pDecoder->stuckCount    = 0;
            pDecoder->bIsStalled    = FALSE;
            bStateChanged           = TRUE;
            newState                = VIDEO_RUNNING;

            NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);
            decoderSettings.mute = false;
            NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings);
            goto flowingComplete;
        }
        goto stalledComplete;
    }

    if(pDecoder->numDecodedPictures == decoderStatus.numDecoded)
    {
        /* First need to make sure that video is running before we determine if we've stalled */
        if(pDecoder->videoStatus.state != VIDEO_RUNNING)
        {
            goto preStallComplete;
        }

        /* Looks like we're stuck. Depending on the mode, we may have to force the display to mute */
        if(pDecoder->stuckCount < DATAFLOW_STUCK_COUNT)
        {
            pDecoder->stuckCount++;
            goto preStallComplete;
        }

        pDecoder->bIsStalled    = TRUE;
        bStateChanged           = TRUE;
        newState                = VIDEO_STOPPED;

        if(pHdiVideo->eChannelChangeMode == NEXUS_VideoDecoder_ChannelChangeMode_eMute)
        {
            NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);
            decoderSettings.mute = true;
            NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings);
        }
        goto stalledComplete;
    }
    else
    {
        pDecoder->stuckCount = 0;
    }

flowingComplete:
    /* Nothing's wrong. Update our count and continue */
    pDecoder->numDecodedPictures = decoderStatus.numDecoded;

stalledComplete:
    if(bStateChanged)
    {
        HDI_PL_VIDEO_STATUS_CHANGED_XT stStatusChange;

        #ifdef BDBG_DEBUG_BUILD
        const char *videostate[] = {"VIDEO_RUNNING", "VIDEO_STOPPED", "VIDEO_ERROR"};
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "New DataFlow STATE: %s", videostate[newState]));
        #endif //BDBG_DEBUG_BUILD

        pDecoder->videoStatus.state         = newState;
        stStatusChange.video_state.state    = newState;
        stStatusChange.change_mask          = HDI_StateChange_eRunState;
        stStatusChange.xconnection          = pDecoder->xconn;
        OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT, &stStatusChange, sizeof(stStatusChange));
    }

preStallComplete:
noErrComplete:
    return;
}

static void Video_StreamChanged_Callback(void *context, int param)
{
    HDI_STATUS      hdiStatus;
    video_update_pl st_video_update_pl;

    if(context == NULL)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received param is NULL"));
        return;
    }

    st_video_update_pl.enable_decoder_count = param;
    st_video_update_pl.pst_decoder          = (VIDEO_Decoder *)context;

    if(OK != (hdiStatus = OSQPostPayload(video_update_ev_queue, VIDEO_STREAM_CHANGED_EVENT, &st_video_update_pl, sizeof(video_update_pl))))
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context 0x%X, param %d status %d", context, param, hdiStatus));
    }
    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Video_StreamChanged_Callback"));
}

static void Video_FirstPtsPassed_Callback(void *context, int param)
{
    VIDEO_Decoder * pDecoder = (VIDEO_Decoder *)context;

    if (pDecoder == NULL)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received param is NULL"));
        return;
    }

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "pDecoder->videoStatus.state %d", pDecoder->videoStatus.state));

    if(pDecoder->videoStatus.state == VIDEO_RUNNING)
    {
        HDI_PL_VIDEO_STATUS_CHANGED_XT stStatusChange;

        stStatusChange.change_mask = HDI_StateChange_eRunState;
        stStatusChange.video_state = pDecoder->videoStatus;
        stStatusChange.xconnection = pDecoder->xconn;

        OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT, &stStatusChange, sizeof(stStatusChange));
    }
    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Video_FirstPtsPassed_Callback"));
}

static void Video_DemuxChanged_Callback(void *context, int param)
{
    HDI_STATUS      hdiStatus;
    video_update_pl st_video_update_pl;

    if(context == NULL)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received param is NULL"));
        return;
    }

    st_video_update_pl.enable_decoder_count = param;
    st_video_update_pl.pst_decoder          = (VIDEO_Decoder *)context;

    if(OK != (hdiStatus = OSQPostPayload(video_update_ev_queue, VIDEO_DEMUX_CHANGED_EVENT, &st_video_update_pl, sizeof(video_update_pl))))
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "context 0x%X, param %d status %d", context, param, hdiStatus));
    }
    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Video_DemuxChanged_Callback"));
}

BOOLEAN BCMVIDEO_IsTeletextEnabled(void)
{
    BOOLEAN RetValue;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    if(pHdiVideo->bTeletextStarted == TTXT_MODE_ON)
        RetValue = true;
    else
        RetValue = false;
    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return RetValue;
}

static void Video_dataReady_Callback(void *context, int param)
{
    VIDEO_Decoder * pDecoder = (VIDEO_Decoder *)context;

    if(pDecoder == NULL)
    {
        return;
    }
}

#define BSYNC_MPEG_STC_RATE     90000
#define BSYNC_PRECISION         4                                   /* calcs are done in 100's of us */
#define BSYNC_SEC_TO_TICK(x) ((x) * upow10(BSYNC_PRECISION))        /* converts from seconds to bsync precision level */
#define BSYNC_TICK_TO_SEC(x) ((x) / upow10(BSYNC_PRECISION))        /* converts from bsync precision level to seconds */
/* Without PR51273 fix*/
/*#define BSYNC_NUM_VSYNC_DELAY 2*/
/* With PR51273 fix*/
#define BSYNC_NUM_VSYNC_DELAY   4
#define BSYNC_VERT_REFRESH_RATE 50

static unsigned int upow10(unsigned int p)
{
    unsigned int i = 0;
    unsigned int m = 1;

    for(; i < p; i++)
    {
        m *= 10;
    }
    return m;
}

static HDI_STATUS Video_CheckInputScale(NEXUS_Rect * inRect, NEXUS_Rect * outRect)
{
    uint32_t inHorzScale, inVertScale;

    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "%d,%d,%d,%d", inRect->x, inRect->y, inRect->width, inRect->height));
    /* Upscale cannot be any more than 133% */
    inHorzScale = outRect->width * 100 / inRect->width;
    inVertScale = outRect->height * 100 / inRect->height;

    if(inHorzScale > 133)
    {
        inRect->width = outRect->width * 3 / 4;
        if((inRect->x + inRect->width) > pHdiVideo->videoWidth)
        {
            inRect->x -= ((inRect->x + inRect->width) - pHdiVideo->videoWidth);
        }
    }

    if(inVertScale > 133)
    {
        inRect->height = outRect->height * 3 / 4;
        if((inRect->y + inRect->height) > pHdiVideo->videoHeight)
        {
            inRect->y -= ((inRect->y + inRect->height) - pHdiVideo->videoHeight);
        }
    }
    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "%d,%d,%d,%d", inRect->x, inRect->y, inRect->width, inRect->height));

    return OK;
}

static HDI_STATUS Video_SetAspectCorrectionMode(VIDEO_Decoder * pDecoder)
{
    NEXUS_SurfaceClientSettings windowSettings;

    NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);

    switch(pDecoder->tvAspectRatio)
    {
        case TV_16_9:
        {
            if(pDecoder->bPillarboxEnabled)
            {
                windowSettings.composition.contentMode = NEXUS_VideoWindowContentMode_eBox;
            }
            else
            {
                windowSettings.composition.contentMode = NEXUS_VideoWindowContentMode_eFull;
            }
        }
        break;

        case TV_4_3:
        {
            if(pDecoder->bLetterboxEnabled)
            {
                windowSettings.composition.contentMode = NEXUS_VideoWindowContentMode_eBox;
            }
            else
            {
                /* Default mode is "Full" */
                windowSettings.composition.contentMode = NEXUS_VideoWindowContentMode_eFull;

                if(pDecoder->videoStatus.state == VIDEO_RUNNING)
                {
                    if(pDecoder->videoStatus.pel_aspect_ratio == AR16_9)
                    {
                        NEXUS_Rect position, clipRect;

                        position = windowSettings.composition.position;

                        if(pDecoder->bManualPanEnabled == FALSE)
                        {
                            /*Auto Panning*/
                            windowSettings.composition.clipRect        = position;
                            windowSettings.composition.contentMode    = NEXUS_VideoWindowContentMode_ePanScan;
                        }
                        else
                        {
                            /*Manual Panning*/
                            clipRect.y      = position.y;
                            clipRect.height = position.height;
                            clipRect.x      = ((position.width / 4) * pDecoder->ManualPanValue) / 100;
                            clipRect.width  = (position.width * 3) / 4;
                            /*Boundary check*/
                            if((clipRect.x + clipRect.width) > position.width)
                            {
                                clipRect.x += (position.width - (clipRect.x + clipRect.width));
                            }
                            clipRect.x += position.x;

                            windowSettings.composition.clipRect = clipRect;
                        }
                    }
                }
            }
        }
        break;

        case TV_ALL_RATIOS:
        {
            /*Just set full to pass over a control of ACR to TV*/
            windowSettings.composition.contentMode    = NEXUS_VideoWindowContentMode_eFull;
        }
        break;

        default:
            break;
    }

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "x %d, y %d, w %d, h %d",
            windowSettings.composition.clipRect.x,
            windowSettings.composition.clipRect.y,
            windowSettings.composition.clipRect.width,
            windowSettings.composition.clipRect.height));

    NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);

    return OK;
}

HDI_STATUS HDIEnableHDIOVideoWindowsXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN input_enable, BOOLEAN output_enable)
{
    NEXUS_Error                 rc;
    HDI_STATUS                    hdiStatus = OK;
    NEXUS_Rect                    outputRect;
    NEXUS_Rect                    inputRect;
    VIDEO_Decoder            *pDecoder;
    NEXUS_SurfaceClientSettings windowSettings;

    BOOLEAN bInputChanged = false;
    BOOLEAN bOutputChanged = false;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, in %d, out %d", decoder, input_enable, output_enable));

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(HDMI != port)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv Port [%d] for SetHDIO OutputVideoWindow", port));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        if(((input_enable != TRUE) && (input_enable != FALSE)) ||
            ((output_enable != TRUE) && (output_enable != FALSE)))
        {
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        /* Validate condition */
        if(input_enable && (pDecoder->bInputIsSet == FALSE))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HDIEnableIOVideoWindowsXt: NO_INPUT_WINDOW"));
            hdiStatus = NO_INPUT_WINDOW;
            break;
        }

        if(output_enable && (pDecoder->bOutputIsSet == FALSE))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HDIEnableIOVideoWindowsXt: NO_OUTPUT_WINDOW"));
            hdiStatus = NO_OUTPUT_WINDOW;
            break;
        }
        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "INFO: IN[%d] [%d] OUT[%d][%d]"
                                                    ,    pDecoder->bInputEnabled
                                                    ,    input_enable
                                                    ,    pDecoder->bOutputEnabled
                                                    ,    output_enable));

        /* See if the input window has changed */
        if(pDecoder->bInputEnabled != input_enable)
        {
            if(input_enable)
            {
                NEXUS_Rect  Rect;

                Rect = pDecoder->input;

                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "<RSK> AR : Ip_Rect[%d:%d:%d:%d] Vid[W:%d-H:%d]"
                                                            ,    Rect.x
                                                            ,    Rect.y
                                                            ,    Rect.width
                                                            ,    Rect.height
                                                            ,    pHdiVideo ->videoWidth
                                                            ,     pHdiVideo ->videoHeight));
                if(((Rect.x + Rect.width) > pHdiVideo->videoWidth) || ((Rect.y + Rect.height) > pHdiVideo->videoHeight))
                {
                    /* With NEXUS, source clipping is handling by changing the scaler output,
                       so map the clipping coordinates into the coordinate space of the display
                    */
                    inputRect.x        = pHdiVideo->videoWidth * (Rect.x) / HDI_MAX_WINDOW_SCALE;
                    inputRect.y        = pHdiVideo->videoHeight * (Rect.y) / HDI_MAX_WINDOW_SCALE;
                    inputRect.width    = pHdiVideo->videoWidth * (Rect.width) / HDI_MAX_WINDOW_SCALE;
                    inputRect.height = pHdiVideo->videoHeight * (Rect.height) / HDI_MAX_WINDOW_SCALE;
                }
                else
                inputRect = pDecoder->input;
            }
            else
            {
                inputRect.x         = 0;
                inputRect.y         = 0;
                inputRect.width     = 0;
                inputRect.height    = 0;
            }
            bInputChanged = true;
        }

        /* See if the output window has changed */
        if(pDecoder->bOutputEnabled != output_enable)
        {
            if(output_enable)
            {
                outputRect = pDecoder->output;
            }
            else
            {
                outputRect.x        = 0;
                outputRect.y        = 0;
                outputRect.width    = pHdiVideo->videoWidth;
                outputRect.height    = pHdiVideo->videoHeight;
            }
            bOutputChanged = true;
        }

        /* Store our new settings */
        pDecoder->bInputEnabled     = input_enable;
        pDecoder->bOutputEnabled    = output_enable;

        if(bInputChanged || bOutputChanged)
        {
            NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);

            if(input_enable)
            {
                if(bOutputChanged)
                {
                    Video_CheckInputScale(&inputRect, &outputRect);
                }
                else
                {
                    NEXUS_Rect rect = {0, 0, pHdiVideo->videoWidth, pHdiVideo->videoHeight};
                    Video_CheckInputScale(&inputRect, &rect);
                }
            }

            if(bInputChanged)
            {
                windowSettings.composition.clipRect = inputRect;
            }

            if(bOutputChanged)
            {
                windowSettings.composition.position = outputRect;
            }

            DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "I/p W[%d] H[%d] x[%d] y[%d]", inputRect.width, inputRect.height, inputRect.x, inputRect.y));
            DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "O/p W[%d] H[%d] x[%d] y[%d]", outputRect.width, outputRect.height, outputRect.x, outputRect.y));

            if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                        &windowSettings)))
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
                hdiStatus = NOT_OK;
                break;
            }
        }
    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetHDOutputVideoWindowXt(DEVICE_NO decoder, AV_PORT port, USHORT x, USHORT y, USHORT width, USHORT height)
{
    NEXUS_Rect      rect;
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    if(width % 2)
    {
        width += 1;
    }

    if(height % 2)
    {
        height += 1;
    }
    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        /* Validate the parameters */
        if(((x + width) > pHdiVideo->videoWidth) || ((y + height) > pHdiVideo->videoHeight))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        /* Set to full screen if width and height are 0 */
        if((width == 0) && height == 0)
        {
            x        = 0;
            y        = 0;
            width    = pHdiVideo->videoWidth;
            height    = pHdiVideo->videoHeight;
        }

        rect.x        = x;
        rect.y        = y;
        rect.width    = width;
        rect.height = height;

        pDecoder->output        = rect;
        pDecoder->bOutputIsSet    = TRUE;

        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bOutputEnabled[%d] ", pDecoder->bOutputEnabled));

        if(pDecoder->bOutputEnabled)
        {
            NEXUS_Error                 rc;
            NEXUS_SurfaceClientSettings windowSettings;

            NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);

            /* If the input video window is enabled, we need to check the scale factor when
               the output window changes. This may cause a change in the input window !
            */
            if(pDecoder->bInputEnabled)
            {
                Video_CheckInputScale(&windowSettings.composition.clipRect, &rect);
            }
            windowSettings.composition.position = rect;

            DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "VD{H[%d] W[%d]}  Pos{H[%d] W[%d] x[%d] [%d] } "
                                                        , windowSettings.composition.virtualDisplay.height
                                                        , windowSettings.composition.virtualDisplay.width
                                                        , windowSettings.composition.position.height
                                                        , windowSettings.composition.position.width
                                                        , windowSettings.composition.position.x
                                                        , windowSettings.composition.position.y));

            if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                        &windowSettings)))
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
                hdiStatus = NOT_OK;
                break;
            }
        }

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIMoveHDOutputVideoWindowXt(DEVICE_NO decoder, AV_PORT port, USHORT x, USHORT y, USHORT width, USHORT height, USHORT steps)
{
    VIDEO_Decoder   *pDecoder;
    HDI_STATUS      hdiStatus = OK;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        /* Validate the parameters */
        if((steps == 0) || ((x + width) > pHdiVideo->videoWidth) || ((y + height) > pHdiVideo->videoHeight))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        /* Set to full screen if width and height are 0 */
        if((width == 0) && (height == 0))
        {
            x       = 0;
            y       = 0;
            width   = pHdiVideo->videoWidth;
            height  = pHdiVideo->videoHeight;
        }
        pDecoder->bOutputIsSet = TRUE;

        if(pDecoder->bOutputEnabled == FALSE)
        {
            /* If output isn't enabled, save rect info*/
            pDecoder->output.x      = x;
            pDecoder->output.y      = y;
            pDecoder->output.width  = width;
            pDecoder->output.height = height;
            break;
        }

        {
            int         i;
            NEXUS_Rect  sOutput;
            int32_t     diffArray[4],
                        adjArray[4],
                        ref;

            /* This algorithm doesn't do anything to minimize the rounding errors. That means
               certain step sizes will produce a "jump" on the last step since we guarantee
               our final destination. Before I spend time and CPU cycles putting together
               something better, find out if it's really necessary...
            */
            int32_t x_step;
            int32_t y_step;
            int32_t w_step;
            int32_t h_step;

            int8_t    x_dir;
            int8_t    y_dir;
            int8_t    w_sizing;
            int8_t    h_sizing;

            /* The logic from here to XYZ is to take care of the fact that step
               size may be under 1 in some cases so we will adjust the # of steps
               so that the step size is at least 1 for all the 4 variables (x,y,w,h)
            */
            diffArray[0] = abs((int32_t)x - (int32_t)pDecoder->output.x);
            diffArray[1] = abs((int32_t)y - (int32_t)pDecoder->output.y);
            diffArray[2] = abs((int32_t)(x+width) - (int32_t)(pDecoder->output.x+pDecoder->output.width));
            diffArray[3] = abs((int32_t)(y+height) - (int32_t)(pDecoder->output.y+pDecoder->output.height));

            ref = 0x7fffffff;
            for(i = 0; i < 4; i++)
            {
                /* Only use the diff. if there is actually a diff. */
                if((diffArray[i] != 0) && (diffArray[i] < ref))
                {
                    ref = diffArray[i];
                }
            }

            if(ref < steps)
            {
                /* This means that step size is going to be below 1 */
                /* Adjust # of steps to this difference */
                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "# of steps adjusted from %d to %d", steps, ref));
                steps = ref;
            }

            /* XYZ */

            /* We are going to make some first order adjustments for taking care of
               the rounding issues. e.g. If we need to move 350 pixels in 100 steps
               we will have a step size of 3 and at the end of 100 steps it will
               leave us with an error of 50 pixels. We cure this by adding a pixel
               every so often to take us close to the final goal. Note that this
               is a first order adjustment only and we will still have some rounding error.
            */
            for(i = 0; i < 4; i++)
            {
                adjArray[i] = 0x7fffffff;
                /* Only do this if there is actually a diff. */
                if((diffArray[i] != 0) && ((diffArray[i] % steps) != 0))
                {
                    /* e.g
                    diffArray[0] = 350 pixels., steps = 100;
                    adjArray[0] = 2. Means every two steps
                    we should add a pixel so we get a smooth move
                    */
                    adjArray[i] = (steps / (diffArray[i] % steps)) + 1;
                    if(adjArray[i])
                    {
                        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Adj[%d] = %d", i, adjArray[i]));
                    }
                }
            }

            x_step = ((int32_t)x - (int32_t)pDecoder->output.x) / steps;
            y_step = ((int32_t)y - (int32_t)pDecoder->output.y) / steps;
            w_step = ((int32_t)width - (int32_t)pDecoder->output.width) / steps;
            h_step = ((int32_t)height - (int32_t)pDecoder->output.height) / steps;

            x_dir       = (pDecoder->output.x>x)? -1: 1; /* -1: window moving toward left; 1: toward right */
            y_dir       = (pDecoder->output.y>y)? -1: 1;
            w_sizing    = (pDecoder->output.width>width)? -1:1; /* -1: getting smaller; 1: getting bigger */
            h_sizing    = (pDecoder->output.height>height)? -1:1;

            /* Start from previous window */
            sOutput = pDecoder->output;

            for(i = 0; i < steps; i++)
            {
                /* Rounding errors could cause us to not hit our target. Look for the last step and correct here */
                if (i == (steps - 1))
                {
                    sOutput.x       = x;
                    sOutput.y       = y;
                    sOutput.width   = width;
                    sOutput.height  = height;
                }
                else
                {
                    /* Add step and other corrections as appropriate */
                    sOutput.x = sOutput.x + x_step;
                    if(((i + 1) % adjArray[0]) == 0)
                    {
                        sOutput.x = sOutput.x + (1 * x_dir);
                    }

                    sOutput.y = sOutput.y + y_step;
                    if(((i + 1) % adjArray[1]) == 0)
                    {
                        sOutput.y = sOutput.y + (1 * y_dir);
                    }

                    sOutput.width = sOutput.width + w_step;
                    if(((i + 1) % adjArray[2]) == 0)
                    {
                        sOutput.width = sOutput.width + (1 * w_sizing);
                    }

                    sOutput.height = sOutput.height + h_step;
                    if(((i + 1) % adjArray[3]) == 0)
                    {
                        sOutput.height = sOutput.height + (1 * h_sizing);
                    }
                }

                if(x_dir > 0)
                {
                    /* moving toward right, check ">" */
                    if(sOutput.x>((int32_t)x))
                    {
                        sOutput.x = x;
                    }
                }
                else
                {
                    /* moving toward left, check "<" */
                    if(sOutput.x<((int32_t)x))
                    {
                        sOutput.x = x;
                    }
                }

                if(y_dir > 0)
                {
                    /* moving toward down, check ">" */
                    if(sOutput.y>((int32_t)y))
                    {
                        sOutput.y = y;
                    }
                }
                else
                {
                    /* moving toward top, check "<" */
                    if(sOutput.y<((int32_t)y))
                    {
                        sOutput.y = y;
                    }
                }

                if(w_sizing > 0)
                {
                    if(sOutput.width>width)
                    {
                        sOutput.width = width;
                    }
                }
                else
                {
                    if(sOutput.width<width)
                    {
                        sOutput.width = width;
                    }
                }

                if(h_sizing > 0)
                {
                    if(sOutput.height>height)
                    {
                        sOutput.height = height;
                    }
                }
                else
                {
                    if(sOutput.height<height)
                    {
                        sOutput.height = height;
                    }
                }

                /* One more boundary check. Due to rounding errors, we may be okay
                   looking at the individual components, but we may have exceeded the max
                */
                if((sOutput.x + sOutput.width) > pHdiVideo->videoWidth)
                {
                    /* Backoff the width in the opposite direction */
                    sOutput.width -= ((sOutput.x + sOutput.width) - pHdiVideo->videoWidth);
                }

                if((sOutput.y + sOutput.height) > pHdiVideo->videoHeight)
                {
                    /* Backoff the width in the opposite direction */
                    sOutput.height -= ((sOutput.y + sOutput.height) - pHdiVideo->videoHeight);
                }

                {
                    NEXUS_Error                 rc;
                    NEXUS_SurfaceClientSettings windowSettings;

                    NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);
                    windowSettings.composition.position = sOutput;

                    if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                                &windowSettings)))
                    {
                        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
                        hdiStatus = NOT_OK;
                        break;
                    }
                }

                if(OK != hdiStatus)
                {
                    break;
                }

                if((sOutput.x == x) && (sOutput.y == y) && (sOutput.width == width) && (sOutput.height == height))
                {
                    break;
                }
            } /* End of for-loop */
            pDecoder->output = sOutput;
        }
    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIGetHDVideoStatusXt(DEVICE_NO          decoder,
                                    AV_PORT         port,
                                    HD_RESOLUTION   *resolution,
                                    ASPECT_RATIOS   *aspect_ratio,
                                    VIDEO_SCAN_MODE *scan_mode)
{
    HDI_STATUS                          hdiStatus = OK;
    VIDEO_STATUS                        stVideoStatus;
    VIDEO_Decoder                       *pDecoder;
    NEXUS_VideoDecoderStreamInformation vidoeStreamInformation;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d is not enabled", decoder));
            break;
        }

        if((resolution == NULL) || (aspect_ratio == NULL) || (scan_mode == NULL))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Out param v_status_p is NULL"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        /* Clear out the structure before we start filling it in */
        memset(resolution, 0x00, sizeof(*resolution));
        memset(aspect_ratio, 0x00, sizeof(*aspect_ratio));
        memset(aspect_ratio, 0x00, sizeof(*aspect_ratio));

        NEXUS_SimpleVideoDecoder_GetStreamInformation(pDecoder->hDecoder, &vidoeStreamInformation);

        resolution->horizontal  = vidoeStreamInformation.sourceHorizontalSize;
        resolution->vertical    = vidoeStreamInformation.sourceVerticalSize;

        /* App doesn't like the fact some streams report 1088 */
        if(resolution->vertical == 1088)
        {
            resolution->vertical = 1080;
        }

        /* Handle the aspect ratio */
        switch (vidoeStreamInformation.aspectRatio)
        {
            case NEXUS_AspectRatio_eUnknown:
            case NEXUS_AspectRatio_e4x3:
                aspect_ratio = AR4_3;
            break;

            /* Square pixel format indicates 1:1 pixel relationship. For
            1280x720 & 1920x1080, this is 16x9 aspect ratio. For 480i/p or
            576i/p, this is 4x3.
            */
            case NEXUS_AspectRatio_eSquarePixel:
            {
                aspect_ratio = AR4_3;
                if (resolution->vertical > LINE_MODE_625_SIZE)
                {
                    aspect_ratio = AR16_9;
                }
            }
            break;

            /* Judge Anamorphic and 15:9 as 16:9*/
            case NEXUS_AspectRatio_e221x1:           /* 2.21:1 */
            case NEXUS_AspectRatio_e15x9:           /* 15:9 */
                DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Look into if this ARC[ARC : %d] can be a 16X9", vidoeStreamInformation.aspectRatio));
            case NEXUS_AspectRatio_e16x9:
                aspect_ratio = AR16_9;
            break;

            case NEXUS_AspectRatio_eSar:
            {
                /*To avoid Crash when sampleAspectRatioY is 0 or displayVerticalSize is 0*/
                if (vidoeStreamInformation.sampleAspectRatioY != 0 && vidoeStreamInformation.sourceVerticalSize != 0)
                {
                    uint32_t PixelAspectRatio   = 0;
                    uint32_t SizeAspectRatio    = 0;
                    uint32_t SourceAspectRatio  = 0;
                    /*    SourceAspectRatio = PixelAspectRatio*SizeAspectRatio
                        PixelAspectRatio can get from sampleAspectRatioX/sampleAspectRatioY.
                        SizeAspectRatio can get from displayHorizontalSize/displayVerticalSize*/

                    /*To avoid float number, mutiply 100 for X and displayHorizontalSize*/
                    PixelAspectRatio    = (vidoeStreamInformation.sampleAspectRatioX * 100) / vidoeStreamInformation.sampleAspectRatioY;
                    SizeAspectRatio     = (vidoeStreamInformation.sourceHorizontalSize * 100) / vidoeStreamInformation.sourceVerticalSize;
                    SourceAspectRatio   = (PixelAspectRatio*SizeAspectRatio + 50) / 100;

                    if(SourceAspectRatio > THRESHOLD_ARC_4_3_16_9)
                    {
                        aspect_ratio = AR16_9;                }
                    else
                    {
                        aspect_ratio = AR4_3;
                    }
                    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NEXUS_AspectRatio_eSar Ratio: %d / %d", vidoeStreamInformation.sampleAspectRatioX, vidoeStreamInformation.sampleAspectRatioY));
                    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NEXUS_AspectRatio_eSar Ratio: %d", SourceAspectRatio));
                }
                else
                {
                    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "StreamInformation is not correct."));
                }
            }
            break;

            default:
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unhandled aspect ratio: %d", vidoeStreamInformation.aspectRatio));
            }
            break;
        }

        {
            /* Look-up table for the frame rates. Map a value returned by the decoder to something
               that HDI is looking for. For unknown or invalid decoder values, pick 29.97 -- HDI doesn't
               give us a value for "I don't know"

               We also need to look at the progressive flag in order to map the
               correct HDI rate.
            */
            const FRAME_RATES frameRateTable[] = {FR_29_97HZ, FR_24, FR_24, FR_25HZ, FR_29_97HZ, FR_30HZ, FR_50HZ, FR_59_94HZ, FR_60HZ};
            const FRAME_RATES frameRateTableProgressive[] = {FR_29_97PHZ, FR_23_976PHZ, FR_24, FR_25PHZ, FR_29_97PHZ, FR_30PHZ, FR_50PHZ, FR_59_94PHZ, FR_60PHZ};

            if (vidoeStreamInformation.frameRate >= NEXUS_VideoFrameRate_eMax)
            {
                vidoeStreamInformation.frameRate = NEXUS_VideoFrameRate_eUnknown;
            }

            if (vidoeStreamInformation.streamProgressive)
            {
                scan_mode = PROGRESSIVE;
            }
            else
            {
                scan_mode = INTERLACED;
            }
        }
    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetHDTVAspectRatioXt(DEVICE_NO decoder,AV_PORT port, ASPECT_RATIOS ratio)
{
    NEXUS_Error                 rc;
    HDI_STATUS                  hdiStatus = OK;
    VIDEO_Decoder               *pDecoder;
    NxClient_DisplaySettings    displaySettings;

    Mutex_Lock(pHdiVideo->hVideoMutex);
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, ratio %d", decoder, ratio));

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(pDecoder->hd_tvAspectRatio == ratio)
        {
            hdiStatus = OK;
            DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "already in the same format current %d, received %d", pDecoder->tvAspectRatio, ratio));
            break;
        }

        NxClient_GetDisplaySettings(&displaySettings);

        switch(ratio)
        {
            case AR4_3:
            {
                if(port == HDMI)
                {
                    displaySettings.aspectRatio                             = NEXUS_DisplayAspectRatio_e4x3;
                    displaySettings.hdmiPreferences.enabled                 = TRUE;
                    displaySettings.hdmiPreferences.followPreferredFormat   = TRUE;
                }
                else
                {
                    /* Nothing to do */
                    hdiStatus = PARAMETER_ERROR;
                }
            }
            break;

            case AR16_9:
            {
                if(port == HDMI)
                {
                    displaySettings.aspectRatio                             = NEXUS_DisplayAspectRatio_e16x9;
                    displaySettings.hdmiPreferences.enabled                 = TRUE;
                    displaySettings.hdmiPreferences.followPreferredFormat   = TRUE;
                }
                else
                {
                    /* Nothing to do */
                    hdiStatus = PARAMETER_ERROR;
                }
            }
            break;

            default:
                hdiStatus = PARAMETER_ERROR;
        }

        if(OK != hdiStatus)
        {
            break;
        }
        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Set AspectRatio[%d]", displaySettings.aspectRatio));

        if(NEXUS_SUCCESS != (rc = NxClient_SetDisplaySettings(&displaySettings)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NxClient_SetDisplaySettings error %d", pDecoder->tvAspectRatio, rc));
            hdiStatus = NOT_OK;
            break;
        }
        pDecoder->hd_tvAspectRatio = ratio;

        Video_SetAspectCorrectionMode(pDecoder);

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIEnableHDLetterPillarboxXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN letterbox_mode, BOOLEAN pillarbox_mode)
{
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d is not enabled", decoder));
            break;
        }

        if((letterbox_mode != TRUE) && (letterbox_mode != FALSE))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        if(pDecoder->bLetterboxEnabled == letterbox_mode)
        {
            DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "No change in settings"));
            //break;
        }

        pDecoder->bLetterboxEnabled = letterbox_mode;
        pDecoder->bPillarboxEnabled = pillarbox_mode;

        Video_SetAspectCorrectionMode(pDecoder);

    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetHDInputVideoWindowXt(DEVICE_NO decoder, AV_PORT port, USHORT pan_horz, USHORT pan_vert, USHORT width, USHORT height)
{
    NEXUS_Rect      rect;
    HDI_STATUS      hdiStatus = OK;
    VIDEO_Decoder   *pDecoder;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    do
    {
        if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
            hdiStatus = PARAMETER_ERROR;
            break;
        }

        /* Validate the parameters */
        if(((pan_horz + width) > HDI_MAX_WINDOW_SCALE) || ((pan_vert + height) > HDI_MAX_WINDOW_SCALE))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
            hdiStatus = PARAMETER_ERROR;
            break;
        }
        pDecoder = &(pHdiVideo->decoder[decoder]);

        /* With NEXUS, source clipping is handling by changing the scaler output,
           so map the clipping coordinates into the coordinate space of the display
        */
        rect.x      = pHdiVideo->videoWidth * pan_horz / HDI_MAX_WINDOW_SCALE;
        rect.y      = pHdiVideo->videoHeight * pan_vert / HDI_MAX_WINDOW_SCALE;
        rect.width  = pHdiVideo->videoWidth * width / HDI_MAX_WINDOW_SCALE;
        rect.height = pHdiVideo->videoHeight * height / HDI_MAX_WINDOW_SCALE;

        rect.x      = pan_horz ;
        rect.y      = pan_vert;
        rect.width  = width;
        rect.height = height;

        pDecoder->input         = rect;
        pDecoder->bInputIsSet   = TRUE;

        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "InputEnabled %d",pDecoder->bInputEnabled));

        if(pDecoder->bInputEnabled)
        {
            NEXUS_Error                 rc;
            NEXUS_SurfaceClientSettings windowSettings;

            NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);

            if(pDecoder->bOutputEnabled)
            {
                Video_CheckInputScale(&rect, &windowSettings.composition.position);
            }
            else
            {
                NEXUS_Rect outRect = {0, 0, pHdiVideo->videoWidth, pHdiVideo->videoHeight};
                Video_CheckInputScale(&rect, &outRect);
            }
            windowSettings.composition.clipRect = rect;

            DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "x %d, y %d, w %d, h %d",
                    windowSettings.composition.clipRect.x,
                    windowSettings.composition.clipRect.y,
                    windowSettings.composition.clipRect.width,
                    windowSettings.composition.clipRect.height));

            if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                                                                        &windowSettings)))
            {
                DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
                hdiStatus = NOT_OK;
                break;
            }
        }
    }while(0);

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDIReserveHDPortXt(DEVICE_NO decoder,AV_PORT port,BOOLEAN reserve)
{
    HDI_STATUS	hdiStatus = OK;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "COMP_ID, INS_LOCAL, SEVERITY_FATAL, Dec:%d, port:%d, Reserve:%d",
                                                                                decoder,
                                                                                port,
                                                                                reserve));

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    if(HDMI != port)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "COMP_ID, INS_LOCAL, SEVERITY_FATAL, Inv Port [%d]", port));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    errComplete:
    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

HDI_STATUS HDISetHDResolutionXt(DEVICE_NO decoder, AV_PORT port, HD_RESOLUTION *resolution, VIDEO_SCAN_MODE scan_mode)
{
    NxClient_DisplaySettings    stDisplaySettings;
    HDI_STATUS                  HdiStatus = OK;
    NEXUS_Error                 nerror;

    Mutex_Lock(pHdiVideo->hVideoMutex);

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Resol H[%d] V[%d] SRat[%d] ScanMod[%d]"
                                                    ,    resolution->horizontal
                                                    ,    resolution->vertical
                                                    ,    resolution->scan_rate
                                                    ,    scan_mode));
    NxClient_GetDisplaySettings(&stDisplaySettings);

    if((resolution->horizontal == 720) && (resolution->vertical == 576))
    {
        if (scan_mode == PROGRESSIVE)
        {
            stDisplaySettings.format = NEXUS_VideoFormat_e576p;
        }
        else
        {
            /*Interlaced - Need to find the exact value for 576i*/
            stDisplaySettings.format = NEXUS_VideoFormat_e480p;
        }
    }
    else if((resolution->horizontal == 1280) && (resolution->vertical == 720))
    {
        if(scan_mode == PROGRESSIVE)
        {
            stDisplaySettings.format = NEXUS_VideoFormat_e720p;
        }
    }
    else if((resolution->horizontal == 1920) && (resolution->vertical == 1080))
    {
        if(scan_mode == PROGRESSIVE)
        {
            stDisplaySettings.format = NEXUS_VideoFormat_e1080p;
        }
        else
        {
            stDisplaySettings.format = NEXUS_VideoFormat_e1080i;
        }
    }
    else if((resolution->horizontal == 640) && (resolution->vertical == 480) && (scan_mode == PROGRESSIVE))
    {
        stDisplaySettings.format = NEXUS_VideoFormat_eVesa640x480p60hz;
    }
    else if((resolution->horizontal == 720) && (resolution->vertical == 480) && (scan_mode == PROGRESSIVE))
    {
        stDisplaySettings.format = NEXUS_VideoFormat_e720p;
    }
    else if((resolution->horizontal == 720) && (resolution->vertical == 483) && (scan_mode == PROGRESSIVE))
    {
        stDisplaySettings.format = NEXUS_VideoFormat_e720x483p;
    }
    else
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv. Resol H[%d] V[%d] SRat[%d] ScanMod[%d]-PAL"
                                                    ,    resolution->horizontal
                                                    ,    resolution->vertical
                                                    ,    resolution->scan_rate
                                                    ,    scan_mode));
        stDisplaySettings.format = NEXUS_VideoFormat_ePal;
    }
    stDisplaySettings.hdmiPreferences.followPreferredFormat = 1;

    nerror = NxClient_SetDisplaySettings(&stDisplaySettings);

    if(NEXUS_SUCCESS != nerror)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv. Resol ERR[%d] H[%d] V[%d] SRat[%d] ScanMod[%d]"
                                                    ,    nerror
                                                    ,    resolution->horizontal
                                                    ,    resolution->vertical
                                                    ,    resolution->scan_rate
                                                    ,    scan_mode));
        HdiStatus = NOT_OK;
    }

    Mutex_Unlock(pHdiVideo->hVideoMutex);

    return HdiStatus;
}

static void Video_Update_Task(void *param)
{
    UBYTE           err         = 0;
    OSMsg           *msg        = NULL;
    void            *payload    = NULL;
    ULONG           msg_event   = 0;
    ULONG           wait_time   = 400;
    video_update_pl *pst_video_update_pl;
    unsigned int    enable_decoder_count;
    VIDEO_Decoder   *pDecoder = NULL;

    while(1)
    {
        if(NULL == (msg = OSQPend(video_update_ev_queue, wait_time, &err)))
        {
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Q empty"));
            continue;
        }

        if(OS_TIMEOUT == err)
        {
            Mutex_Lock(pHdiVideo->hVideoMutex);

            pDecoder = &pHdiVideo->decoder[pHdiVideo->currentDevice];
            Video_Monitor_DataFlow(pDecoder);

            Mutex_Unlock(pHdiVideo->hVideoMutex);
            continue;
        }

        msg_event   = msg->msg_ev;
        payload     = msg->msg_pl;

        Mutex_Lock(pHdiVideo->hVideoMutex);

        pst_video_update_pl     = (video_update_pl *)payload;
        pDecoder                = pst_video_update_pl->pst_decoder;
        enable_decoder_count    = pst_video_update_pl->enable_decoder_count;

        switch(msg->msg_ev)
        {
            case VIDEO_SOURCE_CHANGED_EVENT:
            {
                HDI_STATUS                  hdiStatus;
                NEXUS_VideoDecoderStatus    decoderStatus;

                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "VIDEO_SOURCE_CHANGED_EVENT"));

                hdiStatus = NEXUS_SimpleVideoDecoder_GetStatus(pDecoder->hDecoder, &decoderStatus);

                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "started %d, muted %d, numDecoded %d, numDisplayed %d, numIFramesDisplayed %d",
                                        decoderStatus.started,
                                        decoderStatus.muted,
                                        decoderStatus.numDecoded,
                                        decoderStatus.numDisplayed,
                                        decoderStatus.numIFramesDisplayed));
            }
            break;

            case VIDEO_STREAM_CHANGED_EVENT:
            {
                USHORT                          changeMask;
                HDI_STATUS                      hdiStatus;
                HDI_PL_VIDEO_STATUS_CHANGED_XT  stStatusChange;

                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "VIDEO_STREAM_CHANGED_EVENT"));

                if(OK != (hdiStatus = Video_GetVideoStatus(pDecoder, &(stStatusChange.video_state))))
                {
                    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
                    break;
                }
                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "state %d, horz_size %d, vert_size %d, pel_aspect_ratio %d, frame_rate %d, line_std_allowed %d",
                        stStatusChange.video_state.state,
                        stStatusChange.video_state.horz_size,
                        stStatusChange.video_state.vert_size,
                        stStatusChange.video_state.pel_aspect_ratio,
                        stStatusChange.video_state.frame_rate,
                        stStatusChange.video_state.line_std_allowed));

                if(OK != (hdiStatus = Video_CompareVideoStatus(&(pDecoder->videoStatus), &(stStatusChange.video_state), &changeMask)))
                {
                    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
                    break;
                }
                pDecoder->videoStatus = stStatusChange.video_state;
            }
            break;

            case VIDEO_FIRST_PTS_PASSED_EVENT:
            {
                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "VIDEO_FIRST_PTS_PASSED_EVENT"));

                if(pDecoder->videoStatus.state == VIDEO_RUNNING)
                {
                    HDI_PL_VIDEO_STATUS_CHANGED_XT stStatusChange;

                    stStatusChange.change_mask = HDI_StateChange_eRunState;
                    stStatusChange.video_state = pDecoder->videoStatus;
                    stStatusChange.xconnection = pDecoder->xconn;

                    OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT, &stStatusChange, sizeof(stStatusChange));
                    //BCMAUDIO_VideoIsRunning(TRUE);
                }
            }
            break;

            case VIDEO_DATA_READY_EVENT:
            break;

            case VIDEO_DEMUX_CHANGED_EVENT:
            {
                if((pDecoder->bIsStarted == FALSE) || (pHdiVideo->operatingMode != NORMAL_MODE))
                {
                    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "bIsStarted %d, operatingMode %d",
                                                        pDecoder->bIsStarted, pHdiVideo->operatingMode));
                    break;
                }

                if(pDecoder->bIsDecoding == TRUE)
                {
                    Video_StopDecoder(pDecoder, NEXUS_VideoDecoder_ChannelChangeMode_eMute);  //TBD
                    Video_StartDecoder(pDecoder);
                }
            }
            break;
        }
        OSFreeMsgBuffer(msg);
        Mutex_Unlock(pHdiVideo->hVideoMutex);
    }
}


