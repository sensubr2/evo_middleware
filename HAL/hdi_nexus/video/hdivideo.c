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

#include "hdiosd_impl.h"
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
#define DBG_MSG_VIDEO(X)		NEXUS_SHIM_MSG(X)
#define DBG_WRN_VIDEO(X) 		NEXUS_SHIM_WRN(X)
#define DBG_ERR_VIDEO(X) 		NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_VIDEO(X)
#define DBG_WRN_VIDEO(X)
#define DBG_ERR_VIDEO(X)
#endif //_DEBUG

#define BDBG_DEBUG_BUILD 0
BDBG_MODULE(hdivideo);

/****************************************************************************
    Macros, Defines and Enums
****************************************************************************/
#define HDI_MAX_WINDOW_SCALE    32768
#define HDI_MAX_VIDEO_STANDARD  CS_PAL_H

/* BSPCFG_MAX_NUMBER_DECODER needs to be moved to BSPCFG */
#define LINE_MODE_625_SIZE      576
#define LINE_MODE_525_SIZE      480
#define DATAFLOW_TIMER_START_MS 4000
#define DATAFLOW_TIMER_MS       2000	//1000
#define DATAFLOW_STUCK_COUNT    5		/* 2 Number of times we need to see "stuck" */
#define THRESHOLD_ARC_4_3_16_9           155 /* ((16/9 - 4/3)/2 + (4/3))*100*/
#define DFLT_PREROLL_RATE       1
#define SYNC_ENABLED_DELAY_MS   1000 /* Allow time for syncs to settle */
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

/* All things associated with a display device */
typedef struct {

} BCMVIDEO_Display;

/* All things associated with a decoder device */
typedef struct {
	const BSPCFG_DecoderConfig *pDecoderConfig;
    XCONNECTION xconn;
    BOOLEAN bIsEnabled;
    BOOLEAN bIsDecoding; /* State of the decoder */
    BOOLEAN bIsStarted;  /* State of the driver */
    BOOLEAN bIsStalled;
    BOOLEAN bVideoEnabled;
    BOOLEAN bVideoPlaneEnabled;
    BOOLEAN bLetterboxEnabled;
    BOOLEAN bPillarboxEnabled;

    TV_ASPECT_RATIOS tvAspectRatio;
    TV_ASPECT_RATIOS hd_tvAspectRatio;

    unsigned numDecodedPictures;
    unsigned stuckCount;
    NTIMER_TimerHandle hTimer;

    /* Source (input) Window Control. This is associated w/ a decoder */
    BOOLEAN bInputIsSet;
    BOOLEAN bInputEnabled;
    NEXUS_Rect input;

    /* Output (display) Window Control. This may have to be moved to a
       display path structure
    */
    BOOLEAN bOutputIsSet;
    BOOLEAN bOutputEnabled;
    NEXUS_Rect output;

    /* NEXUS decoder handle and callbacks */
	NEXUS_SimpleVideoDecoderHandle	hDecoder;

    VIDEO_STATUS videoStatus;

    BCMVIDEO_UserDataCCInfo userDataFlags;

	UBYTE 	ManualPanValue;
	BOOLEAN bManualPanSet;
    BOOLEAN bManualPanEnabled;
} BCMVIDEO_Decoder;


/****************************************************************************
    HDIVIDEO Object Context. These are parameters not assigned to a
    decoder
****************************************************************************/
typedef struct {
    const BSPCFG_VideoConfig *pVideoConfig;
    DEVICE_NO  				currentDevice;
    BCMVIDEO_Decoder 		decoder[BSPCFG_MAX_NUMBER_DECODER];

    /* This is the default Video Stop Mode */
    NEXUS_VideoDecoder_ChannelChangeMode eChannelChangeMode;

    BOOLEAN bFrameTickEnable;
    BOOLEAN bSyncsEnabled;
    BOOLEAN bTeletextStarted;

    OPERATING_MODES operatingMode;
    VIDEO_STANDARDS eVideoStandard;

    BOOLEAN bAllow525;
    BOOLEAN bAllow625;

    USHORT videoWidth;
    USHORT videoHeight;

    DECODER_OUTPUT_CAPABILITY stOutputCap;

    BKNI_MutexHandle hVideoMutex;
    BOOLEAN bHdmiHotPlug;

//    USER_DATA_CC_INFO stUserData;
//    BKNI_TaskHandle  hTaskPCRMonitor;

} BCMVIDEO_Context;


/****************************************************************************
    Global Variables
****************************************************************************/
static BCMVIDEO_Context *pHdiVideo = NULL;


/****************************************************************************
    Static Function Prototypes
****************************************************************************/
	static unsigned int upow10(unsigned int p);

static int32_t Video_GetLipsyncDelay(void);

static void Video_SourceChanged_Callback(void *context, int param);
static void Video_StreamChanged_Callback(void *context, int param);
static void Video_FirstPtsPassed_Callback(void *context, int param);
static void Video_DemuxChanged_Callback(void *context, int param);
static void Video_DataFlow_Callback(void *context, int param);
static void Video_ProcessUserData(BCMVIDEO_Decoder * pDecoder, DEVICE_NO decoder, NEXUS_UserDataHeader *pHeader, uint8_t *pBuffer);
static void Video_UserDataReady_Callback(void *context, int param);
static void Video_dataReady_Callback(void *context, int param);

static HDI_STATUS Video_EnableSyncs(BOOLEAN syncs_enabled);
static HDI_STATUS Video_GetVideoStatus(BCMVIDEO_Decoder *pDecoder, VIDEO_STATUS *pVideoStatus);
static HDI_STATUS Video_CompareVideoStatus(VIDEO_STATUS * pOldStatus, VIDEO_STATUS * pNewStatus, USHORT * pChangeMask);
static HDI_STATUS Video_SetVideoStandard(VIDEO_STANDARDS standard);
static HDI_STATUS Video_CheckInputScale(NEXUS_Rect * inRect, NEXUS_Rect * outRect);
static HDI_STATUS Video_SetAspectCorrectionMode(BCMVIDEO_Decoder * pDecoder);
static HDI_STATUS Video_StartDecoder(BCMVIDEO_Decoder * pDecoder);
static HDI_STATUS Video_StopDecoder(BCMVIDEO_Decoder * pDecoder, NEXUS_VideoDecoder_ChannelChangeMode channelChangeMode);

static void Video_HotplugCallback(void *pParam, int iParam);

static void nexusHdmiHotplugCallbackNx(void *context, int param)
{
    NEXUS_Error             nerror      = NEXUS_SUCCESS;
    NxClient_CallbackStatus statusCallback;
	static unsigned int		hdmiOutputHotplugCount = 0xFFFF;

    nerror = NxClient_GetCallbackStatus(&statusCallback);

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "nerror %d, hdmiOutputHotplugCount %d, hdmiOutputHotplug %d", nerror, hdmiOutputHotplugCount, statusCallback.hdmiOutputHotplug));

    if (hdmiOutputHotplugCount == statusCallback.hdmiOutputHotplug)
    {
    	hdmiOutputHotplugCount = statusCallback.hdmiOutputHotplug;
    }
}

static void nexusHdcpStatusCallbackNx(void * context, int param)
{
    NEXUS_Error             nerror      				= NEXUS_SUCCESS;
    NxClient_CallbackStatus statusCallback;
	static unsigned int		hdmiOutputHdcpChangedCount	= 0xFFFF;

    nerror = NxClient_GetCallbackStatus(&statusCallback);

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "nerror %d, hdmiOutputHotplugCount %d, hdmiOutputHotplug %d", nerror, hdmiOutputHdcpChangedCount, statusCallback.hdmiOutputHdcpChanged));

    if(hdmiOutputHdcpChangedCount != statusCallback.hdmiOutputHdcpChanged)
    {
		hdmiOutputHdcpChangedCount = statusCallback.hdmiOutputHdcpChanged;
    }
}

/****************************************************************************
    Initialize the HDI Video driver
****************************************************************************/
HDI_STATUS VIDEO_Init(void)
{
    uint16_t		Count;
    DEVICE_NO 		decoder		= 0;
    HDI_STATUS		hdiStatus 	= OK;
	NEXUS_Error		nerror;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Init"));

    /* Initialize our context */
    if(pHdiVideo == NULL)
    {
        if(NULL == (pHdiVideo = BKNI_Malloc(sizeof(*pHdiVideo))))
        {
        	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "out of memory"));
            return NOT_OK;
        }
        BKNI_Memset(pHdiVideo, 0x00, sizeof(*pHdiVideo));
    }

	/* Get our HDI4 display configuration */
    BSPCFG_GetVideoConfig(&pHdiVideo->pVideoConfig);
	pHdiVideo->bAllow525 = pHdiVideo->pVideoConfig->bSupport525Lines;
	pHdiVideo->bAllow625 = pHdiVideo->pVideoConfig->bSupport625Lines;

    if(BKNI_CreateMutex(&pHdiVideo->hVideoMutex) != BERR_SUCCESS)
    {
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hVideoMutex creation fails"));
		return NOT_OK;
    }

    /* HDI revision21 says that video must be like STANDBY_MODE at init() */
    pHdiVideo->operatingMode = STANDBY_MODE;
    pHdiVideo->operatingMode = NORMAL_MODE;

    /* Default stop mode. This is equivalent to FZ_BLACK */
    pHdiVideo->eChannelChangeMode	= NEXUS_VideoDecoder_ChannelChangeMode_eMute;
    pHdiVideo->eVideoStandard		= CS_PAL_BG;	/* Initialize video standard */

    /* Retrieve the default display geometry */
    {
    	NEXUS_Error					nerror;
        NEXUS_VideoFormatInfo		formatInfo;
		NxClient_DisplaySettings 	stDisplaySettings;

	    NxClient_GetDisplaySettings(&stDisplaySettings);
	    stDisplaySettings.format = NEXUS_VideoFormat_e1080i50hz;
//	    stDisplaySettings.format = NEXUS_VideoFormat_eUnknown; //TBD
	    nerror = NxClient_SetDisplaySettings(&stDisplaySettings);

		NEXUS_VideoFormat_GetInfo(stDisplaySettings.format, &formatInfo);

        pHdiVideo->videoWidth  = formatInfo.digitalWidth;
        pHdiVideo->videoHeight = formatInfo.digitalHeight;

        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "digitalWidth %d, digitalHeight %d", formatInfo.digitalWidth, formatInfo.digitalHeight));
    }

    /* Initialize per-decoder settings that are non-zero */
    for(Count = 0; Count < pHdiVideo->pVideoConfig->numDecoders; Count++)
    {
        BCMVIDEO_Decoder            *pDecoder;
        NxClient_DisplaySettings	displaySettings;

        pDecoder = &(pHdiVideo->decoder[decoder]);
		BSPCFG_GetDecoderConfig(&pDecoder->pDecoderConfig, Count);

        /* The NEXUS decoder was opened in hdidrive so we just need to grab the
           handle.
           Realistically, we only support 1 decoder, but since the  HDI interface supports
           mutltiple decoders, maintain multi-support logic where possible. You never know
        */
        pDecoder->hDecoder = g_BspCfgHandles.hVideoDecoder[Count];
        if(pDecoder->hDecoder == NULL)
        {
        	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pDecoder->hDecoder is NULL"));
            hdiStatus = (NOT_OK);
            goto errComplete;
        }

        /* Spec says video plane should be enabled */
     	/* Window visible will be enabled in entering NORMAL MODE so here is nothing to do*/
        pDecoder->bVideoPlaneEnabled	= TRUE;
        pDecoder->tvAspectRatio			= AR16_9;   //TV_ALL_RATIOS
		pDecoder->hd_tvAspectRatio		= AR16_9;

        /* Initialize the video status. Don't use 0 because we won't detect the initial
           configuration change on any setting that results in a value of 0
        */
        BKNI_Memset(&pDecoder->videoStatus, 0xFF, sizeof(pDecoder->videoStatus));

        /* Default the decoder to stopped state */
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

    /* HDI revision21 says that video must be like STANDBY_MODE at init() */

    /*Without HDIEnableSyncs(), sync will be enabled in NORMAL_MODE.
    This action is a little vogue but it will not cause any issue whether HDIEnableSyncs is called or not anywhere because
    BCMVIDEO_SetOperatingMode will surely call Video_EnableSyncs. It's issue21 spec*/
    pHdiVideo->bSyncsEnabled = TRUE;

    /* Configure our DAC assignments */
    {
        NEXUS_CompositeOutputSettings 	compositeCfg;

		if(pHdiVideo->pVideoConfig->bHasHdmiOutput)
		{
			NEXUS_HdmiOutputOpenSettings 	stHdmiOutputSettings;
			NxClient_CallbackThreadSettings	settingsCallback;

			NxClient_GetDefaultCallbackThreadSettings(&settingsCallback);

			g_BspCfgHandles.hOutputHdmi = NEXUS_HdmiOutput_Open(NEXUS_ALIAS_ID + 0, &stHdmiOutputSettings);

			/* setup hdmi callback thread */
			NEXUS_HdmiOutput_GetDefaultOpenSettings(&stHdmiOutputSettings);

			settingsCallback.hdmiOutputHotplug.callback 	= nexusHdmiHotplugCallbackNx;
			settingsCallback.hdmiOutputHotplug.context		= (void *)g_BspCfgHandles.hOutputHdmi;
			settingsCallback.hdmiOutputHdcpChanged.callback = nexusHdcpStatusCallbackNx;
			settingsCallback.hdmiOutputHdcpChanged.context	= (void *)g_BspCfgHandles.hOutputHdmi;
			nerror = NxClient_StartCallbackThread(&settingsCallback);

			 DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NxClient_StartCallbackThread returns %d", nerror));
		}

		/*Enable Deinterlacing for picture quality*/
	 	{
	 		NEXUS_SimpleVideoDecoderPictureQualitySettings stSVDPQsettings;

    		NEXUS_SimpleVideoDecoder_GetPictureQualitySettings(pHdiVideo->decoder[decoder].hDecoder, &stSVDPQsettings);
    		stSVDPQsettings.mad.deinterlace = true;
    		nerror = NEXUS_SimpleVideoDecoder_SetPictureQualitySettings(pHdiVideo->decoder[decoder].hDecoder, &stSVDPQsettings);

    		DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "NEXUS_SimpleVideoDecoder_SetPictureQualitySettings returns %d", nerror));
	 	}
    }

    /* Inform the core about the number of av decoders and capabilities */
    {
        DECODER_CAPABILITY dec_cap;
        dec_cap.capability = DEC_VIDEO | DEC_AUDIO | DEC_PES_STREAM_DATA | DEC_WST;
        //pHdiVideo->stOutputCap.capability = (SD_PORT_BIT | YPrPb_PORT_BIT | HDMI_PORT_BIT);
        //pHdiVideo->stOutputCap.capability = (SD_PORT_BIT);
        pHdiVideo->stOutputCap.capability = (HDMI_PORT_BIT);
        CORESetAVDecodersXt(pHdiVideo->pVideoConfig->numDecoders);
        CORESetDecoderCapabilitiesXt(decoder, &dec_cap);
        CORESetDecoderOutputXt(decoder, &pHdiVideo->stOutputCap);
    }
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hdiStatus %d", hdiStatus));

errComplete:
    return hdiStatus;
}

/****************************************************************************
    Match the video decoder with an xconnection and mark it as enabled.
    NOTE: The decoder number is ordinal and zero-based. We can use
    it as an array index
****************************************************************************/
HDI_STATUS BCMVIDEO_EnableDecoder(XCONNECTION xconn, DEVICE_NO decoder)
{
    NEXUS_Error								rc;
    HDI_STATUS 								hdiStatus = OK;
    BCMVIDEO_Decoder 						*pDecoder;
    NEXUS_VideoDecoderSettings				decoderSettings;
    NEXUS_VideoDecoderExtendedSettings		extradecoderSettings;
	NEXUS_SimpleVideoDecoderStartSettings	simpleVideoDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, decoder %d", decoder, xconn));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    pHdiVideo->currentDevice = decoder;

    if(pDecoder->bIsEnabled)
    {
        if(pDecoder->xconn == xconn)
        {
            /* We've already opened the decoder */
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder already enabled for the same xconn %d ", xconn));
            hdiStatus = OK;
            goto noErrComplete;
        }
        else
        {
            /* Trying to open the decoder again with a different xconn */
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder already enabled for the different xconn %d ", xconn));
            hdiStatus = NOT_OK;
            goto errComplete;
        }
    }

	NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&simpleVideoDecoder);
	simpleVideoDecoder.displayEnabled = true;
	NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&simpleVideoDecoder);

    /* Set the default decoder properties */
	NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);

    decoderSettings.channelChangeMode = pHdiVideo->eChannelChangeMode;

    /* Fired when the source format being fed to display changes */
    //NEXUS_CallbackDesc_Init(&(decoderSettings.sourceChanged));
	decoderSettings.sourceChanged.callback = Video_SourceChanged_Callback;
    decoderSettings.sourceChanged.context	= pDecoder;
    decoderSettings.sourceChanged.param 	= decoder;

    /* Fired when the source format changes */
    //NEXUS_CallbackDesc_Init(&(decoderSettings.streamChanged));
    decoderSettings.streamChanged.callback	= Video_StreamChanged_Callback;
    decoderSettings.streamChanged.context	= pDecoder;
    decoderSettings.streamChanged.param 	= decoder;

    /* Fired when we get the first passed PTS. This guarantees that when we send
       the VIDEO_RUNNING event, the video will be visible as soon as the app. enables
       the video plane.
    */
    //NEXUS_CallbackDesc_Init(&(decoderSettings.firstPtsPassed));
    decoderSettings.firstPtsPassed.callback	= Video_FirstPtsPassed_Callback;
    decoderSettings.firstPtsPassed.context 	= pDecoder;
    decoderSettings.firstPtsPassed.param 	= decoder;

    /* Fired when application userdata is available (userDataEnabled == true) */
    //NEXUS_CallbackDesc_Init(&(decoderSettings.appUserDataReady));
    decoderSettings.appUserDataReady.callback	= Video_UserDataReady_Callback;
    decoderSettings.appUserDataReady.context 	= pDecoder;
    decoderSettings.appUserDataReady.param 		= decoder;

    /* if HDIEnableVideoXt was already called in decoder_disable state, this rootin have to renew it*/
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
		goto errComplete;
    }

    NEXUS_SimpleVideoDecoder_GetExtendedSettings(pDecoder->hDecoder, &extradecoderSettings);
    /* Fired at every field or frame*/
    //NEXUS_CallbackDesc_Init(&(extradecoderSettings.dataReadyCallback));
    extradecoderSettings.dataReadyCallback.callback	= Video_dataReady_Callback;
    extradecoderSettings.dataReadyCallback.context 	= pDecoder;
    extradecoderSettings.dataReadyCallback.param 	= decoder;

    if(NEXUS_SUCCESS != (rc = NEXUS_SimpleVideoDecoder_SetExtendedSettings(pDecoder->hDecoder, &extradecoderSettings)))
    {
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_VideoDecoder_SetExtendedSettings failed %d ", rc));
		hdiStatus = NOT_OK;
		goto errComplete;
    }

    /*Whenever video decoder is enabled, decoder have to be connected to window*/ //ayappanc TBD
    //NEXUS_VideoWindow_AddInput(g_BspCfgHandles.hSdWindow, NEXUS_VideoDecoder_GetConnector(pDecoder->hDecoder));

    /* Tell the demux object to inform us anytime something changes */
    DEMUX_RegisterVideoCallback(Video_DemuxChanged_Callback, pHdiVideo, decoder);

    pDecoder->xconn			= xconn;
    pDecoder->bIsEnabled 	= TRUE;

errComplete:
noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Disable the video decoder
****************************************************************************/
HDI_STATUS BCMVIDEO_DisableDecoder(DEVICE_NO decoder)
{
    NEXUS_Error								rc;
    HDI_STATUS 								hdiStatus = OK;
    BCMVIDEO_Decoder						*pDecoder;
    NEXUS_SimpleVideoDecoderStartSettings	simpleVideoDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld", decoder));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

	NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&simpleVideoDecoder);
	simpleVideoDecoder.displayEnabled = false;
	NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&simpleVideoDecoder);

#if 0	//ayappanc TBD
    /*Whenever video decoder is disabled, decoder have to be removed from window*/
    rc = NEXUS_VideoWindow_RemoveInput(g_BspCfgHandles.hSdWindow, NEXUS_VideoDecoder_GetConnector(pDecoder->hDecoder));
    if(rc != NEXUS_SUCCESS){
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
    }

	if(pHdiVideo->pVideoConfig->bIsSimulDisplay){
		rc = NEXUS_VideoWindow_RemoveInput(g_BspCfgHandles.hHdWindow, NEXUS_VideoDecoder_GetConnector(pDecoder->hDecoder));
		if(rc != NEXUS_SUCCESS){
			DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
		}
	}
#endif

    DEMUX_RegisterVideoCallback(NULL, NULL, 0);

    pHdiVideo->decoder[decoder].bIsEnabled = FALSE;

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/******************************************************************************
    Control video output without affecting the decoder
    This function should control both the video and the gfx planes
******************************************************************************/
HDI_STATUS HDIEnableVideoXt(DEVICE_NO decoder, BOOLEAN video_enabled)
{
    NEXUS_Error					rc;
    HDI_STATUS 					hdiStatus = OK;
    BCMVIDEO_Decoder 			*pDecoder;
    NEXUS_VideoDecoderSettings	decoderSettings;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "video_enabled %d", video_enabled));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    if ((video_enabled != TRUE) && (video_enabled != FALSE))
    {
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    if (pDecoder->bVideoEnabled == video_enabled)
    {
        /* Nothing to do */
        hdiStatus = OK;
        goto noErrComplete;
    }

    pDecoder->bVideoEnabled = video_enabled;

    /* Be careful - HDIEnableVideoXt() can be called before HDIEnableDecoderXt(). */
    if (pDecoder->bIsEnabled == FALSE)
    {
        /*if HDIEnableDecoderXt was not called, decoder handle would be Null
        so in this case just return and leave it to be set in HDIEnableDecoderXt*/
        hdiStatus = OK;
        goto noErrComplete;
    }

    /*Enable/disable video was performed by decoder unmute/mute*/
    NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);

    if(video_enabled)
    {
        decoderSettings.mute = false;
    }
    else
    {
        decoderSettings.mute = true;
    }

    rc = NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings);

    if (rc != NEXUS_SUCCESS)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
        hdiStatus = NOT_OK;
        goto errComplete;
    }

errComplete:
noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Control visibility of the video plane
****************************************************************************/
HDI_STATUS HDIEnableVideoPlaneXt(DEVICE_NO decoder, BOOLEAN video_plane_enabled)
{
    NEXUS_Error					rc;
    HDI_STATUS 					hdiStatus = OK;
    BCMVIDEO_Decoder 			*pDecoder;
    NEXUS_SurfaceClientSettings stHdVideoSurfaceClientsettings;

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "video_plane_enabled %d", video_plane_enabled));
	video_plane_enabled = 1;

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    if ((video_plane_enabled != TRUE) && (video_plane_enabled != FALSE))
    {
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    if (pDecoder->bVideoPlaneEnabled == video_plane_enabled)
    {
        /* Nothing to do */
        goto noChangesComplete;
    }

    if (pHdiVideo->operatingMode != NORMAL_MODE)
    {
        /* Driver must be in standby. Don't enable the window, but store the state
           and let OSD know what happened.
        */
        goto noErrComplete;
    }

	NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &stHdVideoSurfaceClientsettings);

	stHdVideoSurfaceClientsettings.composition.visible  = video_plane_enabled;

    if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
    															&stHdVideoSurfaceClientsettings)))
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
        hdiStatus = NOT_OK;
        goto errComplete;
    }

noErrComplete:
    pDecoder->bVideoPlaneEnabled = video_plane_enabled;

noChangesComplete:
errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hdiStatus %d", hdiStatus));

    return hdiStatus;
}

/****************************************************************************
    Control the display output
****************************************************************************/
HDI_STATUS HDIEnableSyncs(BOOLEAN syncs_enabled)
{
    HDI_STATUS hdiStatus = OK;

	/* ayappanc TBD depricated ???? */
	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, syncs_enabled %d", syncs_enabled)); return FEATURE_NOT_SUPPORTED;

    if((syncs_enabled != TRUE) && (syncs_enabled != FALSE))
    {
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if (pHdiVideo->bSyncsEnabled == syncs_enabled)
    {
        goto noErrComplete;
    }

    if(pHdiVideo->operatingMode != NORMAL_MODE)
    {
        /* Driver must be in standby. Don't enable syncs. */
        goto noErrComplete;
    }

    hdiStatus = Video_EnableSyncs(syncs_enabled);

    if(hdiStatus == OK)
    {
        pHdiVideo->bSyncsEnabled = syncs_enabled;
    }

noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Start video decode
****************************************************************************/
HDI_STATUS HDIStartVideoXt(DEVICE_NO decoder)
{
    HDI_STATUS hdiStatus = OK;
    BCMVIDEO_Decoder * pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld", decoder));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    /* Validate the decoder number */
    if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
    	goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    if (pDecoder->bIsStarted)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Already started"));
        goto noErrComplete;
    }

    if(pHdiVideo->operatingMode != NORMAL_MODE)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Box in standby state"));
        goto noErrComplete;
    }

    hdiStatus = Video_StartDecoder(pDecoder);

    if (hdiStatus != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
        goto errComplete;
    }

	/* Start ASTM */
	//BCMASTM_Start(BCMAstm_DecoderControl_Video);

noErrComplete:
    pDecoder->bIsStarted = TRUE;

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Stop video decode
****************************************************************************/
HDI_STATUS HDIStopVideoXt(DEVICE_NO decoder, VIDEO_STOP_MODES video_stop_mode)
{
    HDI_STATUS							hdiStatus = OK;
    BCMVIDEO_Decoder 					*pDecoder;
    NEXUS_VideoDecoder_ChannelChangeMode eChannelChangeMode;

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    /* For now, make sure we see when video is started & stopped */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, video_stop_mode %d", decoder, video_stop_mode));

    if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    if(pDecoder->bIsStarted == FALSE)
    {
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "video decoder is already stopped", decoder));
        hdiStatus = OK;
        goto noErrComplete;
    }

    /* Qualify the stop mode value */
    switch (video_stop_mode)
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
        	goto errComplete;
    }

    if(pDecoder->bIsDecoding == FALSE)
    {
        /* We may have stopped decode because of decode line restrictions or because
           we're in standby mode. Either way, don't try to stop it again.
        */
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "video decoder is already stopped", decoder));
        goto noErrComplete;
    }

	/* Stop ASTM */	//ayappanc TBD
	//BCMASTM_Stop(BCMAstm_DecoderControl_Video);

    hdiStatus = Video_StopDecoder(pDecoder, eChannelChangeMode);

noErrComplete:
    if(pDecoder->videoStatus.state != VIDEO_STOPPED)
    {
        HDI_PL_VIDEO_STATUS_CHANGED_XT stStatusChange;

        stStatusChange.video_state.state 	= VIDEO_STOPPED;
        stStatusChange.change_mask			= HDI_StateChange_eRunState;
        stStatusChange.xconnection 			= pDecoder->xconn;
        DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "New STATE: %s", "VIDEO_STOPPED"));
        OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT, &stStatusChange, sizeof(stStatusChange));
    }
    pDecoder->bIsStarted = FALSE;

    /* Clear the old video status. Don't use 0 because we won't detect the initial
       configuration change on any setting that results in a value of 0
    */
    BKNI_Memset(&pDecoder->videoStatus, 0xFF, sizeof(pDecoder->videoStatus));
    pDecoder->videoStatus.state = VIDEO_STOPPED;

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Set the default video stop mode.
****************************************************************************/
HDI_STATUS HDISetDefaultStopModeXt(VIDEO_STOP_MODES default_stop_mode)
{
    HDI_STATUS								hdiStatus = OK;
    NEXUS_Error								rc;
    BCMVIDEO_Decoder 						*pDecoder;
    NEXUS_VideoDecoderSettings 				decoderSettings;
    NEXUS_VideoDecoder_ChannelChangeMode 	eChannelChangeMode;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "default_stop_mode %d", default_stop_mode));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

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
                eChannelChangeMode = 0; /* Make compiler happy */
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

    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Return the decoder's status
****************************************************************************/
HDI_STATUS HDIGetVideoStatusXt(DEVICE_NO decoder, VIDEO_STATUS * v_status_p)
{
    HDI_STATUS			hdiStatus = OK;
    VIDEO_STATUS 		stVideoStatus;
    BCMVIDEO_Decoder 	*pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld", decoder));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
    	goto errComplete;
    }

    if(v_status_p == NULL)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Out param v_status_p is NULL"));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    if(OK == (hdiStatus = Video_GetVideoStatus(pDecoder, &stVideoStatus)))
    {
        *v_status_p = stVideoStatus;
    }

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Define how we will respond to the two different line standards
****************************************************************************/
HDI_STATUS HDISetAllowedLineStandards(BOOLEAN allow_625, BOOLEAN allow_525)
{
    HDI_STATUS status = OK;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "allow_625 %d, allow_525 %d", allow_625, allow_525));	//ayappanc TBD

    if(((allow_625 != TRUE) && (allow_625 != FALSE)) || ((allow_525 != TRUE) && (allow_525 != FALSE)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
    	return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    do
    {
        if(pHdiVideo->bAllow525 != allow_525)
        {
            if(pHdiVideo->pVideoConfig->bSupport525Lines)
            {
                pHdiVideo->bAllow525 = allow_525;
            }
            else
            {
                status = HARDWARE_RESTRICTION;
                break;
            }
        }

        if(pHdiVideo->bAllow625 != allow_625)
        {
            if(pHdiVideo->pVideoConfig->bSupport625Lines)
            {
                pHdiVideo->bAllow625 = allow_625;
            }
            else
            {
                status = HARDWARE_RESTRICTION;
                break;
            }
        }
    }
    while(0);

    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return status;
}

/****************************************************************************
    Define the portion of the source video which is to be displayed
****************************************************************************/
HDI_STATUS HDISetInputVideoWindowXt(DEVICE_NO decoder, USHORT pan_horz, USHORT pan_vert, USHORT width, USHORT height)
{
    NEXUS_Rect			rect;
    HDI_STATUS 			hdiStatus = OK;
    BCMVIDEO_Decoder 	*pDecoder;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, panh %d, panv %d, w %d, h %d", decoder, pan_horz, pan_vert, width, height));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    /* Validate the parameters */
    if(((pan_horz + width) > HDI_MAX_WINDOW_SCALE) || ((pan_vert + height) > HDI_MAX_WINDOW_SCALE))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    /* With NEXUS, source clipping is handling by changing the scaler output,
       so map the clipping coordinates into the coordinate space of the display
    */
    rect.x		= pHdiVideo->videoWidth * pan_horz / HDI_MAX_WINDOW_SCALE;
    rect.y		= pHdiVideo->videoHeight * pan_vert / HDI_MAX_WINDOW_SCALE;
    rect.width	= pHdiVideo->videoWidth * width / HDI_MAX_WINDOW_SCALE;
    rect.height = pHdiVideo->videoHeight * height / HDI_MAX_WINDOW_SCALE;

    rect.x		= pan_horz ;
    rect.y		= pan_vert;
    rect.width	= width;
    rect.height = height;

    pDecoder->input			= rect;
    pDecoder->bInputIsSet	= TRUE;

    if(pDecoder->bInputEnabled)
    {
        NEXUS_Error					rc;
        NEXUS_SurfaceClientSettings	windowSettings;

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
            goto errComplete;
        }
    }

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Define the size and position of the display window
****************************************************************************/
HDI_STATUS HDISetOutputVideoWindowXt(DEVICE_NO decoder, USHORT x, USHORT y, USHORT width, USHORT height)
{
    NEXUS_Rect			rect;
    HDI_STATUS 			hdiStatus = OK;
    BCMVIDEO_Decoder 	*pDecoder;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, x %d, y %d, w %d, h %d", decoder, x, y, width, height));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

    if(width % 2)
    {
    	width += 1;
    }

    if(height % 2)
    {
    	height += 1;
	}
    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    /* Validate the parameters */
    if(((x + width) > pHdiVideo->videoWidth) || ((y + height) > pHdiVideo->videoHeight))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    /* Set to full screen if width and height are 0 */
    if((width == 0) && height == 0)
    {
        x		= 0;
        y		= 0;
        width	= pHdiVideo->videoWidth;
        height	= pHdiVideo->videoHeight;
    }

    rect.x		= x;
    rect.y		= y;
    rect.width	= width;
    rect.height	= height;

    pDecoder->output		= rect;
    pDecoder->bOutputIsSet	= TRUE;

    if(pDecoder->bOutputEnabled)
    {
        NEXUS_Error					rc;
        NEXUS_SurfaceClientSettings	windowSettings;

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
            goto errComplete;
        }
    }

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Allow the CORE to move the display window
****************************************************************************/
HDI_STATUS HDIMoveOutputVideoWindowXt(DEVICE_NO decoder, USHORT x, USHORT y, USHORT width, USHORT height, USHORT steps)
{
    HDI_STATUS hdiStatus = OK;
    BCMVIDEO_Decoder * pDecoder;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, x %d, y %d, w %d, h %d, s %d", decoder, x, y, width, height, steps));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    /* Validate the parameters */
    if((steps == 0) || ((x + width) > pHdiVideo->videoWidth) || ((y + height) > pHdiVideo->videoHeight))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    /* Set to full screen if width and height are 0 */
    if((width == 0) && (height == 0))
    {
        x		= 0;
        y		= 0;
        width	= pHdiVideo->videoWidth;
        height 	= pHdiVideo->videoHeight;
    }

    pDecoder->bOutputIsSet = TRUE;

    if(pDecoder->bOutputEnabled == FALSE)
    {
        /* If output isn't enabled, save rect info*/
        pDecoder->output.x		= x;
        pDecoder->output.y		= y;
        pDecoder->output.width	= width;
        pDecoder->output.height = height;
        goto noErrComplete;
    }

    {
        int			i;
        NEXUS_Rect	sOutput;
        int32_t		diffArray[4],
        			adjArray[4],
        			ref;

        /* This algorithm doesn't do anything to minimize the rounding errors. That means
           certain step sizes will produce a "jump" on the last step since we guarantee
           our final destination. Before I spend time and CPU cycles putting together
           something better, find out if it's really necessary...
        */
        int32_t	x_step;
        int32_t y_step;
        int32_t w_step;
        int32_t h_step;

        int8_t	x_dir;
        int8_t	y_dir;
        int8_t	w_sizing;
        int8_t	h_sizing;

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

        x_dir		= (pDecoder->output.x>x)? -1: 1; /* -1: window moving toward left; 1: toward right */
        y_dir		= (pDecoder->output.y>y)? -1: 1;
        w_sizing	= (pDecoder->output.width>width)? -1:1; /* -1: getting smaller; 1: getting bigger */
        h_sizing	= (pDecoder->output.height>height)? -1:1;

        /* Start from previous window */
        sOutput = pDecoder->output;

        for(i = 0; i < steps; i++)
        {
            /* Rounding errors could cause us to not hit our target. Look for the last step and correct here */
            if (i == (steps - 1))
            {
                sOutput.x		= x;
                sOutput.y  		= y;
                sOutput.width	= width;
                sOutput.height	= height;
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
				NEXUS_Error 				rc;
				NEXUS_SurfaceClientSettings windowSettings;

				NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);
				windowSettings.composition.position = sOutput;

                if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
                															&windowSettings)))
                {
					DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
					hdiStatus = NOT_OK;
					goto errComplete;
                }
            }

            if((sOutput.x == x) && (sOutput.y == y) && (sOutput.width == width) && (sOutput.height == height))
            {
                break;
            }
        } /* End of for-loop */
        pDecoder->output = sOutput;
    }

errComplete:
noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}
/****************************************************************************
    Enable/disable the input & output video windows
****************************************************************************/
HDI_STATUS HDIEnableIOVideoWindowsXt(DEVICE_NO decoder, BOOLEAN input_enable, BOOLEAN output_enable)
{
    NEXUS_Error					rc;
    HDI_STATUS 					hdiStatus = OK;
    NEXUS_Rect 					outputRect;
    NEXUS_Rect 					inputRect;
    BCMVIDEO_Decoder 			*pDecoder;
	NEXUS_SurfaceClientSettings windowSettings;

    BOOLEAN bInputChanged = false;
    BOOLEAN bOutputChanged = false;

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, in %d, out %d", decoder, input_enable, output_enable));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    if(((input_enable != TRUE) && (input_enable != FALSE)) ||
    	((output_enable != TRUE) && (output_enable != FALSE)))
    {
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    /* Validate condition */
    if(input_enable && (pDecoder->bInputIsSet == FALSE))
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_INPUT_WINDOW"));
        hdiStatus = NO_INPUT_WINDOW;
        goto errComplete;
    }

    if (output_enable && (pDecoder->bOutputIsSet == FALSE)) {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_OUTPUT_WINDOW"));
        hdiStatus = NO_OUTPUT_WINDOW;
        goto errComplete;
    }

    /* See if the input window has changed */
    if (pDecoder->bInputEnabled != input_enable)
    {
        if(input_enable)
        {
            inputRect = pDecoder->input;
        }else
        {
            inputRect.x			= 0;
            inputRect.y 		= 0;
            inputRect.width		= 0;
            inputRect.height	= 0;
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
            outputRect.x		= 0;
            outputRect.y		= 0;
            outputRect.width	= pHdiVideo->videoWidth;
            outputRect.height	= pHdiVideo->videoHeight;
        }
        bOutputChanged = true;
    }

    /* Store our new settings */
    pDecoder->bInputEnabled		= input_enable;
    pDecoder->bOutputEnabled 	= output_enable;

    if(bInputChanged || bOutputChanged)
    {
        if(pHdiVideo->pVideoConfig->bIsSimulDisplay)	//ayappanc TBD
        {
            NEXUS_DisplayModule_SetUpdateMode(NEXUS_DisplayUpdateMode_eManual);
        }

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
            goto errComplete;
		}
    }

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Set the display's aspect ratio
****************************************************************************/
HDI_STATUS HDISetTVAspectRatioXt(DEVICE_NO decoder, TV_ASPECT_RATIOS TV_display)
{
    NEXUS_Error					rc;
    HDI_STATUS 					hdiStatus = OK;
    BCMVIDEO_Decoder 			*pDecoder;
	NxClient_DisplaySettings	displaySettings;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, TV_display %d", decoder, TV_display));
    return OK;
#endif //ENABLE_AR_AUTO_MODE
    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, TV_display %d", decoder, TV_display));

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    if(pDecoder->tvAspectRatio == TV_display)
    {
        /* Nothing to do */
        hdiStatus = OK;
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "already in the same format current %d, received %d", pDecoder->tvAspectRatio, TV_display));
        //goto noErrComplete;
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
        goto errComplete;
    }

    if(NEXUS_SUCCESS != (rc = NxClient_SetDisplaySettings(&displaySettings)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NxClient_SetDisplaySettings error %d", pDecoder->tvAspectRatio, rc));
        hdiStatus = NOT_OK;
        goto errComplete;
    }

    pDecoder->tvAspectRatio = TV_display;

    Video_SetAspectCorrectionMode(pDecoder);

errComplete:
noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Control letterbox mode for a 16x9 image on a 4x3 display
****************************************************************************/
HDI_STATUS HDIEnableLetterboxModeXt(DEVICE_NO decoder, BOOLEAN letterbox_mode)
{
    HDI_STATUS			hdiStatus = OK;
    BCMVIDEO_Decoder	*pDecoder;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, letterbox_mode %d", decoder, letterbox_mode));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
    	goto errComplete;
    }

    if((letterbox_mode != TRUE) && (letterbox_mode != FALSE))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    if(pDecoder->bLetterboxEnabled == letterbox_mode)
    {
        /* Nothing to do */
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "No change in settings"));
        goto noErrComplete;
    }

    pDecoder->bLetterboxEnabled = letterbox_mode;

    Video_SetAspectCorrectionMode(pDecoder);

errComplete:
noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Control pillarbox mode for a 4x3 image on a 16x9 display
****************************************************************************/
HDI_STATUS HDIEnablePillarBoxModeXt(DEVICE_NO decoder, BOOLEAN pillarbox_mode)
{
    HDI_STATUS			hdiStatus = OK;
    BCMVIDEO_Decoder	*pDecoder;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, pillarbox_mode %d", decoder, pillarbox_mode));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
    	goto errComplete;
    }


    if((pillarbox_mode != TRUE) && (pillarbox_mode != FALSE))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    if(pDecoder->bPillarboxEnabled == pillarbox_mode)
    {
        /* Nothing to do */
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "No change in settings"));
        goto noErrComplete;
    }

    pDecoder->bPillarboxEnabled = pillarbox_mode;

    Video_SetAspectCorrectionMode(pDecoder);

errComplete:
noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Put display in manual pan mode. THIS IS A HORIZONTAL PAN ONLY. The spec
    does not define vertical pan (i.e. 4:3 content on a 16:9 display)
****************************************************************************/
HDI_STATUS HDISetManualPanXt(DEVICE_NO decoder, UBYTE pan)
{
    HDI_STATUS hdiStatus = OK;
	BCMVIDEO_Decoder * pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, pan %d", decoder, pan));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
    	goto errComplete;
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
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);
    /* translate to vertical pan values... */

	/*Always save params*/
	pDecoder->ManualPanValue 	= pan;
	pDecoder->bManualPanSet		= TRUE;

	Video_SetAspectCorrectionMode(pDecoder);

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Enable manual pan/scan control
****************************************************************************/
HDI_STATUS HDIEnableManualPanningXt(DEVICE_NO decoder, BOOLEAN manual_pan)
{
    HDI_STATUS hdiStatus = OK;
    BCMVIDEO_Decoder * pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, pan %d", decoder, manual_pan));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
    	goto errComplete;
    }

    if((manual_pan != TRUE) && (manual_pan != FALSE))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

	if(pDecoder->bManualPanSet == FALSE)
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_PAN_VALUE"));
		hdiStatus = NO_PAN_VALUE;
		goto errComplete;
	}

	/*Always save params*/
    pDecoder->bManualPanEnabled = manual_pan;

	Video_SetAspectCorrectionMode(pDecoder);


errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Control the transparency level of the video plane
****************************************************************************/
HDI_STATUS HDISetVideoPlaneFadeXt(DEVICE_NO decoder, UBYTE video_transparency)
{
    NEXUS_Error					rc;
    HDI_STATUS 					hdiStatus = OK;
    NEXUS_VideoWindowSettings	windowSettings;

	/* ayappanc TBD depricated ???? */
	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returned forcefully, decoder %ld, trans 0x%X", decoder, video_transparency)); return FEATURE_NOT_SUPPORTED;

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
    	goto errComplete;
    }

    NEXUS_VideoWindow_GetSettings(g_BspCfgHandles.hSdWindow, &windowSettings);
    windowSettings.alpha = video_transparency;
    rc = NEXUS_VideoWindow_SetSettings(g_BspCfgHandles.hSdWindow, &windowSettings);
    if(rc)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
        hdiStatus = NOT_OK;
        goto errComplete;
    }

    /*windowSettings is same for both CVBS/RGB and Hdmi, so it can be reused*/
    if(pHdiVideo->pVideoConfig->bIsSimulDisplay)
    {
        NEXUS_VideoWindow_GetSettings(g_BspCfgHandles.hHdWindow, &windowSettings);
        windowSettings.alpha = video_transparency;
        rc = NEXUS_VideoWindow_SetSettings(g_BspCfgHandles.hHdWindow, &windowSettings);
        if (rc != NEXUS_SUCCESS)
        {
        	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
            hdiStatus = NOT_OK;
            goto errComplete;
        }
    }
errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Enable the vsync tick
****************************************************************************/
HDI_STATUS HDIEnableFrameTick(BOOLEAN frame_tick_enabled)
{
    HDI_STATUS hdiStatus = OK;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "frame_tick_enabled %d", frame_tick_enabled));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    switch(frame_tick_enabled)
    {
        case TRUE:
        case FALSE:
            pHdiVideo->bFrameTickEnable = frame_tick_enabled;
    	break;

        default:
            hdiStatus = PARAMETER_ERROR;
            goto errComplete;
    }

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Set the color of the video background plane
****************************************************************************/
HDI_STATUS HDISetBackgroundXt(DEVICE_NO decoder, YUV_COLOUR * colour_p)
{
    unsigned					argb;
    unsigned					ayuv;
    HDI_STATUS 					hdiStatus = OK;
    NEXUS_Error 				rc;
	NxClient_DisplaySettings	displaySettings;

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %d, y %d, u %d, v %d", decoder, colour_p->y, colour_p->u, colour_p->v));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    /* Validate only the decoder number, not whether or not it's enabled.
       Background color can be set before device is enabled.
    */
    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    if (colour_p == NULL)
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
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Allow the CORE to control the composite video output standard
****************************************************************************/
HDI_STATUS HDISetVideoStandard(VIDEO_STANDARDS standard)
{
    int			i;
    uint32_t    NumVideoStandards;
    HDI_STATUS	hdiStatus = OK;

    /* Compile time assert in case the max value has changed in the header file */
    BDBG_CASSERT(HDI_MAX_VIDEO_STANDARD == CS_PAL_H);

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    /* Count the # of video standards allowed */
    NumVideoStandards = 0;
    while(pHdiVideo->pVideoConfig->videoStandards[NumVideoStandards] != -1)
    {
        NumVideoStandards++;
    }

    if(NumVideoStandards == 1)
    {
		/* If we support only one video standard the HDI4 spec. says that we should return a parameter error */
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED"));
        hdiStatus = FEATURE_NOT_SUPPORTED;
        goto errComplete;
    }

    if(standard > HDI_MAX_VIDEO_STANDARD)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    i = 0;
    hdiStatus = HARDWARE_RESTRICTION;
    while(pHdiVideo->pVideoConfig->videoStandards[i] != -1)
    {
        if(standard == pHdiVideo->pVideoConfig->videoStandards[i])
        {
            hdiStatus = Video_SetVideoStandard(standard);
            pHdiVideo->eVideoStandard = standard;
            break;
        }
        i++;
    }

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Allow the CORE to modify parameters used by anti-taping mechanism
****************************************************************************/
HDI_STATUS HDISetAnalogueCopyProtectionXt(DEVICE_NO decoder, AV_PORT port, ANTI_TAPING_PARAMS *anti_taping_p)
{
    HDI_STATUS hdiStatus = OK;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld", decoder));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if (BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Enable/disable the anti-taping mechanism
****************************************************************************/
HDI_STATUS HDIPreventTapingXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN taping_prevented)
{
    HDI_STATUS hdiStatus = OK;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, taping_prevented %d", decoder, taping_prevented));

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Allow the CORE to control re-insertion of teletext into the VBI
****************************************************************************/
HDI_STATUS HDISetTeletextMode(TTXT_MODES ttxt_mode)
{
    HDI_STATUS hdiStatus = OK;
    BCMVIDEO_Decoder * pDecoder;
    DEMUX_DemuxStatus demuxStatus;
    NEXUS_VideoDecoderSettings decoderSettings;
    NEXUS_DisplayVbiSettings   vbiSettings;
    DEVICE_NO decoder = pHdiVideo->currentDevice;

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "mode %d", ttxt_mode)); return FEATURE_NOT_IMPLEMENTED;

    if((ttxt_mode != TTXT_MODE_ON) && (ttxt_mode != TTXT_MODE_OFF))
    {
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    /* Assuming the device No as 0 as it is a single decode system */
    pDecoder = &(pHdiVideo->decoder[decoder]);

    DEMUX_GetDemuxStatus(pDecoder->xconn, &demuxStatus);

    if (!demuxStatus.TeletextPidSet) {
        /* PID is not set by calling HDISetConsumerPidsXt */
        hdiStatus = NO_PID;
        goto errComplete;
    }

    if (pHdiVideo->bTeletextStarted == ttxt_mode) {
        /* If the required state is same as the current do nothing */
        hdiStatus = OK;
        goto noErrComplete;
    }

    NEXUS_VideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);
    if (ttxt_mode == TTXT_MODE_OFF) {
        //decoderSettings.userDataEnabled = false;
        /* Do not turn off all user data */
    } else {
        decoderSettings.userDataEnabled = true;
    }
    NEXUS_VideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings);

    NEXUS_Display_GetVbiSettings(g_BspCfgHandles.hSdDisplay, &vbiSettings);
    if (ttxt_mode == TTXT_MODE_OFF)
    {
        vbiSettings.teletextEnabled = false;
        vbiSettings.teletextRouting = false;
    }
    else
    {
        vbiSettings.teletextEnabled = true;
        vbiSettings.teletextRouting = false;
    }
    NEXUS_Display_SetVbiSettings(g_BspCfgHandles.hSdDisplay, &vbiSettings);

    pHdiVideo->bTeletextStarted = ttxt_mode;

errComplete:
noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Allow CORE to obtain video user data
****************************************************************************/
HDI_STATUS HDIEnableVideoUserDataXt(DEVICE_NO decoder, VIDEO_USER_DATA user_field, BOOLEAN pict_coding_ext)
{
    HDI_STATUS hdiStatus = OK;
    BCMVIDEO_Decoder * pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "user_field %d, pict_coding_ext %d", user_field, pict_coding_ext)); return FEATURE_NOT_IMPLEMENTED;

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    if ((user_field != VIDEO_USER_DATA_1) &&
        (user_field != VIDEO_USER_DATA_2) &&
        (user_field != VIDEO_USER_DATA_3)) {

        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    if ((user_field != VIDEO_USER_DATA_1) &&
        (user_field != VIDEO_USER_DATA_2) &&
        (user_field != VIDEO_USER_DATA_3)) {

        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    switch (user_field) {
        case VIDEO_USER_DATA_1:
            if (pDecoder->userDataFlags.enableSeq) {
                hdiStatus = NOT_OK;
            } else {
                pDecoder->userDataFlags.enableSeq = TRUE;
            }
            break;
        case VIDEO_USER_DATA_2:
            if (pDecoder->userDataFlags.enableGOP) {
                hdiStatus = NOT_OK;
            } else {
                pDecoder->userDataFlags.enableGOP = TRUE;
            }
            break;
        case VIDEO_USER_DATA_3:
            if (pDecoder->userDataFlags.enablePicture) {
                hdiStatus = NOT_OK;
            } else {
                pDecoder->userDataFlags.enablePicture = TRUE;
                pDecoder->userDataFlags.enablePictureCodingExt = pict_coding_ext;

            }
            break;
        default:
            hdiStatus = PARAMETER_ERROR;
    }

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
    Allow CORE to disable user data collection
****************************************************************************/
HDI_STATUS HDIDisableVideoUserDataXt(DEVICE_NO decoder, VIDEO_USER_DATA user_field)
{
    HDI_STATUS hdiStatus = OK;
    BCMVIDEO_Decoder * pDecoder;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "user_field %d", user_field)); return FEATURE_NOT_IMPLEMENTED;

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if (BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    switch (user_field) {
        case VIDEO_USER_DATA_1:
            if (!pDecoder->userDataFlags.enableSeq)
            {
                hdiStatus = NOT_OK;
            } else {
                pDecoder->userDataFlags.enableSeq = FALSE;
            }
            break;
        case VIDEO_USER_DATA_2:
            if (!pDecoder->userDataFlags.enableGOP)
            {
                hdiStatus = NOT_OK;
            } else {
                pDecoder->userDataFlags.enableGOP = FALSE;
            }
            break;
        case VIDEO_USER_DATA_3:
            if (! pDecoder->userDataFlags.enablePicture)
            {
                hdiStatus = NOT_OK;
            } else {
                pDecoder->userDataFlags.enablePicture = FALSE;
                pDecoder->userDataFlags.enablePictureCodingExt = FALSE;
            }
            break;
        default:
            hdiStatus = PARAMETER_ERROR;
    }

errComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/****************************************************************************
   HDISetVBIXt
****************************************************************************/
HDI_STATUS HDISetVBIXt(DEVICE_NO decoder, AV_PORT port, HDI_VBI_DATA *vbi_data_p)
{
	HDI_STATUS hdiStatus = OK;
	NEXUS_DisplaySettings displaySettings;

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld", decoder)); return FEATURE_NOT_IMPLEMENTED;

	BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}
	switch(vbi_data_p->vbi_type){
		case HDI_VBI_CGMS:
			if(pHdiVideo->pVideoConfig->vbi.bCgmsSupported || pHdiVideo->pVideoConfig->vbi.bApsSupported){
				if(pHdiVideo->pVideoConfig->vbi.bCgmsSupported ){
					NEXUS_Display_GetSettings(g_BspCfgHandles.hSdDisplay, &displaySettings);
					if(BCMVIDEO_Vbi_IsCgmsWithWss(displaySettings.format))
					{
						if(vbi_data_p->control == true)
						{
							hdiStatus = BCMVIDEO_Vbi_WssEnable(WssBitMaskMode_Copy, true);
							if(hdiStatus)
							{
								DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
								goto errComplete;
							}
							hdiStatus = BCMVIDEO_Vbi_SetWssData(WssBitMaskMode_Copy, vbi_data_p->vbi_info.cgms_p->cgms);
							if(hdiStatus)
							{
								DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
								goto errComplete;
							}
						}
						else
						{
							/*Copy free*/
							hdiStatus = BCMVIDEO_Vbi_SetWssData(WssBitMaskMode_Copy, 0x0);
							if(hdiStatus)
							{
								DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
								goto errComplete;
							}
							hdiStatus = BCMVIDEO_Vbi_WssEnable(WssBitMaskMode_Copy, false);
							if(hdiStatus)
							{
								DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
								goto errComplete;
							}
						}
					}else
					{
						hdiStatus = BCMVIDEO_Vbi_CgmsEnable(true);
						if(hdiStatus)
						{
							DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
							goto errComplete;
						}
						hdiStatus = BCMVIDEO_Vbi_SetCgmsData(CgmsBitMaskMode_Copy1, vbi_data_p->vbi_info.cgms_p->cgms);
						if(hdiStatus)
						{
							DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
							goto errComplete;
						}
					}
				}

				if(pHdiVideo->pVideoConfig->vbi.bApsSupported)
				{
					hdiStatus = BCMVIDEO_Vbi_CgmsEnable(true);
					if(hdiStatus)
					{
						DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
						goto errComplete;
					}
					hdiStatus = BCMVIDEO_Vbi_SetCgmsData(CgmsBitMaskMode_Copy2, vbi_data_p->vbi_info.cgms_p->aps);
					if(hdiStatus)
					{
						DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
						goto errComplete;
					}
				}
			}else
			{
				DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED %d", FEATURE_NOT_SUPPORTED));
				hdiStatus = (FEATURE_NOT_SUPPORTED);
				goto errComplete;
			}
		break;

		case HDI_VBI_WSS:
			/*HDI spec issue22 is still not clear to implement this feature.*/
			if(pHdiVideo->pVideoConfig->vbi.bWssSupported)
			{
				if(vbi_data_p->control == true)
				{
					hdiStatus = BCMVIDEO_Vbi_WssEnable(WssBitMaskMode_Arc, true);
					if(hdiStatus)
					{
						DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
						goto errComplete;
					}
				}
				else
				{
					/*0x8 is 4x3 and full*/
					hdiStatus = BCMVIDEO_Vbi_SetWssData(WssBitMaskMode_Arc, 0x8);
					if(hdiStatus)
					{
						DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
						goto errComplete;
					}
					hdiStatus = BCMVIDEO_Vbi_WssEnable(WssBitMaskMode_Arc, false);
					if(hdiStatus)
					{
						DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
						goto errComplete;
					}
				}
			}
			else
			{
				DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED %d", FEATURE_NOT_SUPPORTED));
				hdiStatus = (FEATURE_NOT_SUPPORTED);
				goto errComplete;
			}
		break;

		default:
			hdiStatus = PARAMETER_ERROR;
			goto errComplete;
		break;
	}


errComplete:
	BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

	return hdiStatus;
}



/****************************************************************************
    Set the operating mode of the video driver
****************************************************************************/
HDI_STATUS BCMVIDEO_SetOperatingMode(OPERATING_MODES mode)
{
    NEXUS_Error nerr;
    HDI_STATUS hdiStatus = OK;
    BCMVIDEO_Decoder * pDecoder;
    NEXUS_VideoWindowSettings windowSettings, windowHdSettings;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "mode %d", mode)); return FEATURE_NOT_IMPLEMENTED;

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(pHdiVideo->operatingMode == mode)
    {
        /* Nothing to change */
        goto noErrComplete;
    }

    pDecoder = &(pHdiVideo->decoder[pHdiVideo->currentDevice]);

    /* We can control video visibility either by mute control of the decoder or window
       control of the display. They are essentially the same mechanism, but we may need
       to support not only multi-decoder systems but also multi-display systems.
    */

    /* Control will be as follows:
       StandbyMode: window invisible -> syncs disabled
        NormalMode: syncs enabled -> delay for syncs to settle -> window visible

        We don't change the state flags because we need to honor the driver state
        when we come out of standby.
    */
    NEXUS_VideoWindow_GetSettings(g_BspCfgHandles.hSdWindow, &windowSettings);
    if(pHdiVideo->pVideoConfig->bIsSimulDisplay){
        NEXUS_VideoWindow_GetSettings(g_BspCfgHandles.hHdWindow, &windowHdSettings);
    }

    switch(mode) {
        case NORMAL_MODE:
            if (pHdiVideo->bSyncsEnabled) {
                /* If the application has syncs enabled, turn them back on */
                Video_EnableSyncs(TRUE);
                /* Allow time for the syncs to settle before we continue */
                BKNI_Sleep(SYNC_ENABLED_DELAY_MS);
            }

#ifdef STOP_DECODER_IN_STANDBY
            if ((pDecoder->bIsStarted == TRUE) && (pDecoder->bIsDecoding == FALSE))
            {
                Video_StartDecoder(pDecoder);
				/* Start ASTM */
				//BCMASTM_Start(BCMAstm_DecoderControl_Video);
            }
#endif

            if (pDecoder->bVideoPlaneEnabled == TRUE) {
                /* Turn the window back on if the app didn't disable it while we were
                   in standby
                */
                windowSettings.visible = true;
                nerr = NEXUS_VideoWindow_SetSettings(g_BspCfgHandles.hSdWindow, &windowSettings);
                if(nerr)
                {
                	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerr %d", nerr));
                }
                /*windowSettings is same for both CVBS/RGB and Hdmi, so it can be reused*/
                if(pHdiVideo->pVideoConfig->bIsSimulDisplay)
                {
                    windowHdSettings.visible = true;
                    nerr = NEXUS_VideoWindow_SetSettings(g_BspCfgHandles.hHdWindow, &windowHdSettings);
                    if (nerr != NEXUS_SUCCESS)
                    {
                    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerr %d", nerr));
                	}
        		}
            }
            break;
        case STANDBY_MODE:
            /* Disable syncs & video/gfx windows. Everything else remains active. */
            windowSettings.visible = false;
            nerr = NEXUS_VideoWindow_SetSettings(g_BspCfgHandles.hSdWindow, &windowSettings);
            if(nerr)
            {
            	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerr %d", nerr));
            }
                /*windowSettings is same for both CVBS/RGB and Hdmi, so it can be reused*/
            if(pHdiVideo->pVideoConfig->bIsSimulDisplay)
            {
                windowHdSettings.visible = false;
                nerr = NEXUS_VideoWindow_SetSettings(g_BspCfgHandles.hHdWindow, &windowHdSettings);
                if(nerr != NEXUS_SUCCESS)
                {
                    DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "nerr %d", nerr));
                }
            }

            /* During standby, the verifier stops processing keys, but the descramblers are
               still enabled and "garbage" is being sent into the CDB. Not good. We're not
               supposed to disable the decoder, but it may be the best thing to do for a couple reasons:
               1) No garbage data in the CDB means no chance the decoder will crash
               2) Coming out of standby means the decoder must find a new ITR, so the chances
                  are that this will be a much cleaner transition then the case where decrypted
                  data starts flowing.
            */
#ifdef STOP_DECODER_IN_STANDBY
            if (pDecoder->bIsDecoding) {
				/* Stop ASTM */
				//BCMASTM_Stop(BCMAstm_DecoderControl_Video);
                Video_StopDecoder(pDecoder, NEXUS_VideoDecoder_ChannelChangeMode_eMute);
            }
#endif

            Video_EnableSyncs(FALSE);
            break;
        case SHUTDOWN_MODE:
            /* We don't support this right now */
            hdiStatus = HARDWARE_RESTRICTION;
            goto errComplete;
            break;
        default:
            hdiStatus = PARAMETER_ERROR;
            goto errComplete;
    }

    pHdiVideo->operatingMode = mode;

errComplete:
noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return OK;
}

/****************************************************************************
    Determine if the decoder is both valid, but it doesn't have to be enabled
****************************************************************************/
HDI_STATUS BCMVIDEO_IsValidAVDevice(DEVICE_NO decoder)
{
    if (decoder >= pHdiVideo->pVideoConfig->numDecoders)
    {
        return PARAMETER_ERROR;
    }
    return OK;
}

/****************************************************************************
    Determine if the decoder is both valid and enabled
****************************************************************************/
HDI_STATUS BCMVIDEO_IsEnabledAVDevice(DEVICE_NO decoder)
{
    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        return PARAMETER_ERROR;
    }

    /* QCTools doesn't enable the decoder first, so this call fails */
    if (pHdiVideo->decoder[decoder].bIsEnabled == FALSE)
    {
        return NOT_OK;
    }
    return OK;
}

/****************************************************************************
****************************************************************************/
bool BCMVIDEO_IsDecoderStarted(void)
{
    return pHdiVideo->decoder[pHdiVideo->currentDevice].bIsStarted;
}

/****************************************************************************
    STATIC FUNCTIONS
****************************************************************************/

/****************************************************************************
****************************************************************************/
static HDI_STATUS Video_StartDecoder(BCMVIDEO_Decoder * pDecoder)
{
	NEXUS_Error								rerror;
    HDI_STATUS 								hdiStatus = OK;
    DEMUX_DemuxStatus 						demuxStatus;
    NEXUS_VideoDecoderSettings 				decoderSettings;
	NEXUS_SimpleVideoDecoderStartSettings	videoProgram;

    DEMUX_GetDemuxStatus(pDecoder->xconn, &demuxStatus);

    if(demuxStatus.videoPidChannel == NULL)
    {
    	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "videoPidChannel is NULL"));
        hdiStatus = NO_PID;
        goto errComplete;
    }

    /* We may have modified the stop mode settings last time we stopped video. Make sure we set the default again */
    NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);

    /* Set the mode initially. This simplifies our logic */
    decoderSettings.channelChangeMode = pHdiVideo->eChannelChangeMode;	//ayappanc TBD

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Start Deoder: Max. Wid[%d] Hgt[%d]", decoderSettings.maxWidth, decoderSettings.maxHeight));

	/* Showing video on First I frame will cause abnormal video until decoder get TSM lock but it will give us better channel change performance.
	The recommandation is to disable bMpegPrerollSupported.	*/
    if((demuxStatus.videoCodec == NEXUS_VideoCodec_eMpeg1 ||
    	demuxStatus.videoCodec == NEXUS_VideoCodec_eMpeg2 ||
    	demuxStatus.videoCodec == NEXUS_VideoCodec_eH264 ||
    	demuxStatus.videoCodec == NEXUS_VideoCodec_eH265) &&
		(pDecoder->pDecoderConfig->bMpegPrerollSupported == TRUE))
	{
        if(pHdiVideo->eChannelChangeMode == NEXUS_VideoDecoder_ChannelChangeMode_eMute)
        {
            decoderSettings.channelChangeMode = NEXUS_VideoDecoder_ChannelChangeMode_eMuteUntilFirstPicture;
        }
        else
        {
            decoderSettings.channelChangeMode = NEXUS_VideoDecoder_ChannelChangeMode_eHoldUntilFirstPicture;
        }
    }

    /* Video may have stalled, causing us to put the decoder into mute mode. We've cleared
       the bIsStalled flag in HDIStopVideoXt, which is the correct thing to do, so check here
       if the video window is visible and force unmute if it is
    */
    if(pDecoder->bVideoEnabled)
    {
        decoderSettings.mute = false;
    }
    /* Add fixed lipsync delay */
    decoderSettings.ptsOffset = Video_GetLipsyncDelay();

	NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings);

	NEXUS_SimpleVideoDecoder_GetDefaultStartSettings(&videoProgram);

    videoProgram.settings.codec 		= demuxStatus.videoCodec;
    videoProgram.settings.pidChannel	= demuxStatus.videoPidChannel;
    videoProgram.settings.stcChannel 	= demuxStatus.stcChannel;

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

    if((demuxStatus.videoCodec == NEXUS_VideoCodec_eMpeg1 ||
    	demuxStatus.videoCodec == NEXUS_VideoCodec_eMpeg2 ||
    	demuxStatus.videoCodec == NEXUS_VideoCodec_eH264 ||
    	demuxStatus.videoCodec == NEXUS_VideoCodec_eH265) &&
		(pDecoder->pDecoderConfig->bMpegPrerollSupported == TRUE))
	{
        /*PrerollRate 2 is looks smooth in MpegII*/
        videoProgram.settings.prerollRate = DFLT_PREROLL_RATE;
    }

    /* Start Decoders */
	if(NEXUS_SUCCESS != (rerror = NEXUS_SimpleVideoDecoder_SetStcChannel(pDecoder->hDecoder, videoProgram.settings.stcChannel)))
	{
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rerror %d", rerror));
        hdiStatus = NOT_OK;
        goto errComplete;
	}

	if(NEXUS_SUCCESS != (rerror = NEXUS_SimpleVideoDecoder_Start(pDecoder->hDecoder, &videoProgram)))
	{
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rerror %d", rerror));
        hdiStatus = NOT_OK;
        goto errComplete;
	}

    if(pDecoder->hTimer)
    {
        NTIMER_CancelTimer(pDecoder->hTimer);
    }

    /* Start our flow timer so we can check video status */
    pDecoder->hTimer		= NTIMER_ScheduleTimer(DATAFLOW_TIMER_START_MS, Video_DataFlow_Callback, pDecoder, 0);
    pDecoder->bIsDecoding   = TRUE;

errComplete:
    return hdiStatus;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS Video_StopDecoder(BCMVIDEO_Decoder * pDecoder, NEXUS_VideoDecoder_ChannelChangeMode channelChangeMode)
{
    HDI_STATUS					hdiStatus = OK;
    NEXUS_VideoDecoderSettings	decoderSettings;

	NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);

    /* If the video_stop_mode does not match our default, we need to change it before we stop the decoder */
    if(decoderSettings.channelChangeMode != channelChangeMode)
    {
        decoderSettings.channelChangeMode = channelChangeMode;
		NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings);
    }

    if(pDecoder->hTimer)	// ayappanc TBD
    {
        NTIMER_CancelTimer(pDecoder->hTimer);
        pDecoder->hTimer = NULL;
    }

	NEXUS_SimpleVideoDecoder_Stop(pDecoder->hDecoder);

#ifndef NEXUS_BCM_HDI_TWEAK		// ayappanc TBD
    BCMAUDIO_VideoIsRunning(FALSE);
#endif //!NEXUS_BCM_HDI_TWEAK

    pDecoder->bIsDecoding	= FALSE;
    pDecoder->bIsStalled	= FALSE;
    pDecoder->stuckCount	= 0;
    pDecoder->numDecodedPictures	= 0;

    return hdiStatus;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS Video_EnableSyncs(BOOLEAN syncs_enabled)
{
    NEXUS_PlatformConfiguration platformConfig;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "syncs_enabled %d", syncs_enabled)); return FEATURE_NOT_IMPLEMENTED;

    NEXUS_Platform_GetConfiguration(&platformConfig);

    /* Don't modify our state variable inside this private function. The state variable
    reflects the configuration requested by the application. We make decisions internally
    based on what the app has requested and we need to keep these states separate
    */
    if (syncs_enabled) {
        NEXUS_Display_AddOutput(g_BspCfgHandles.hSdDisplay,
            NEXUS_CompositeOutput_GetConnector(platformConfig.outputs.composite[0]));

        if (pHdiVideo->pVideoConfig->bHasComponentOutput) {
			if(pHdiVideo->pVideoConfig->bIsSimulDisplay){
	            NEXUS_Display_AddOutput(g_BspCfgHandles.hHdDisplay,
	                NEXUS_ComponentOutput_GetConnector(platformConfig.outputs.component[0]));
			}else{
	            NEXUS_Display_AddOutput(g_BspCfgHandles.hSdDisplay,
	                NEXUS_ComponentOutput_GetConnector(platformConfig.outputs.component[0]));
			}
        }

        if (pHdiVideo->pVideoConfig->bHasHdmiOutput && pHdiVideo->bHdmiHotPlug) {

			if(pHdiVideo->pVideoConfig->bIsSimulDisplay){
	            NEXUS_Display_AddOutput(g_BspCfgHandles.hHdDisplay,
	                NEXUS_HdmiOutput_GetVideoConnector(platformConfig.outputs.hdmi[0]));
			}else{
				NEXUS_Display_AddOutput(g_BspCfgHandles.hSdDisplay,
	                NEXUS_HdmiOutput_GetVideoConnector(platformConfig.outputs.hdmi[0]));
			}
        }
    } else {
        NEXUS_Display_RemoveOutput(g_BspCfgHandles.hSdDisplay,
            NEXUS_CompositeOutput_GetConnector(platformConfig.outputs.composite[0]));

        if (pHdiVideo->pVideoConfig->bHasComponentOutput) {
			if(pHdiVideo->pVideoConfig->bIsSimulDisplay){
	            NEXUS_Display_RemoveOutput(g_BspCfgHandles.hHdDisplay,
	                NEXUS_ComponentOutput_GetConnector(platformConfig.outputs.component[0]));
			}else{
	            NEXUS_Display_RemoveOutput(g_BspCfgHandles.hSdDisplay,
	                NEXUS_ComponentOutput_GetConnector(platformConfig.outputs.component[0]));
			}
        }

        if (pHdiVideo->pVideoConfig->bHasHdmiOutput && pHdiVideo->bHdmiHotPlug) {
			if(pHdiVideo->pVideoConfig->bIsSimulDisplay){
	            NEXUS_Display_RemoveOutput(g_BspCfgHandles.hHdDisplay,
	                NEXUS_HdmiOutput_GetVideoConnector(platformConfig.outputs.hdmi[0]));
			}else{
	            NEXUS_Display_RemoveOutput(g_BspCfgHandles.hSdDisplay,
	                NEXUS_HdmiOutput_GetVideoConnector(platformConfig.outputs.hdmi[0]));
			}
        }
    }
    /* SCART RGB/YC will be handled */
    if (pHdiVideo->pVideoConfig->bHasComponentOutput == FALSE) {
        BCMSCART_EnableVideo(syncs_enabled);
    }

    return OK;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS
Video_CompareVideoStatus(VIDEO_STATUS * pOldStatus, VIDEO_STATUS * pNewStatus, USHORT * pChangeMask)
{
    HDI_STATUS hdiStatus = OK;

    const char * asFrameRateString[] = {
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

    /* Clear the existing change mask */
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
        /* Nothing changed, so there's nothing to do. This may happen if we choose
           to stop the decoder but we don't inform the middleware (STANDBY mode?)
        */
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "StateChange called but no changes found"));
    }

    return hdiStatus;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS Video_GetVideoStatus(BCMVIDEO_Decoder * pDecoder, VIDEO_STATUS * pVideoStatus)
{
    HDI_STATUS							hdiStatus = OK;
    NEXUS_VideoDecoderStreamInformation vidoeStreamInformation;

    /* Clear out the structure before we start filling it in */
    BKNI_Memset(pVideoStatus, 0x00, sizeof(*pVideoStatus));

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
                uint32_t PixelAspectRatio 	= 0;
                uint32_t SizeAspectRatio	= 0;
                uint32_t SourceAspectRatio	= 0;
                /*	SourceAspectRatio = PixelAspectRatio*SizeAspectRatio
					PixelAspectRatio can get from sampleAspectRatioX/sampleAspectRatioY.
		            SizeAspectRatio can get from displayHorizontalSize/displayVerticalSize*/

                /*To avoid float number, mutiply 100 for X and displayHorizontalSize*/
                PixelAspectRatio	= (vidoeStreamInformation.sampleAspectRatioX * 100) / vidoeStreamInformation.sampleAspectRatioY;
                SizeAspectRatio		= (vidoeStreamInformation.sourceHorizontalSize * 100) / vidoeStreamInformation.sourceVerticalSize;
                SourceAspectRatio	= (PixelAspectRatio*SizeAspectRatio + 50) / 100;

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

    /* Check the line mode. Not sure what this means in terms of HD resolutions */
    pVideoStatus->line_std_allowed = TRUE;
    switch(vidoeStreamInformation.sourceVerticalSize)
    {
        case LINE_MODE_525_SIZE:
        {
            if(pHdiVideo->bAllow525 == FALSE)
            {
                pVideoStatus->line_std_allowed = FALSE;
            }
        }
        break;

        case LINE_MODE_625_SIZE:
        {
        	if(pHdiVideo->bAllow625 == FALSE)
        	{
                pVideoStatus->line_std_allowed = FALSE;
            }
        }
        break;

        default:
            /* Not sure what to do if it's not 480 or 576 */
        break;
    }
    return hdiStatus;
}

/****************************************************************************
    Fired when the source format being fed to display changes
****************************************************************************/
static void Video_SourceChanged_Callback(void *context, int param)
{
    BSTD_UNUSED(Video_SourceChanged_Callback);
    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "SourceChanged"));
}

/****************************************************************************
    Called by our timer in order to check CDB state
****************************************************************************/
static void Video_DataFlow_Callback(void *context, int param)
{
    VIDEO_STATE newState = VIDEO_RUNNING;
    BOOLEAN bStateChanged = FALSE;
    NEXUS_VideoDecoderStatus decoderStatus;
    NEXUS_VideoDecoderSettings decoderSettings;
    BCMVIDEO_Decoder * pDecoder = (BCMVIDEO_Decoder *)context;

    pDecoder->hTimer = NULL;

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(pDecoder->bIsStarted == FALSE)
    {
        /* Probably the last callback after decode was stopped. Don't schedule another one */
        goto noErrComplete;
    }

    if(pDecoder->bIsDecoding == FALSE)
    {
        /* Must've stopped decoder for line check */
        pDecoder->stuckCount = 0;
        goto preStallComplete;
    }

	NEXUS_SimpleVideoDecoder_GetStatus(pDecoder->hDecoder, &decoderStatus);

    if(pDecoder->bIsStalled)
    {
        /* Decoder was already stalled. Now we're checking to see if data is flowing again */
        if(pDecoder->numDecodedPictures != decoderStatus.numDecoded)
        {
            pDecoder->stuckCount = 0;
            pDecoder->bIsStalled = FALSE;
            bStateChanged = TRUE;
            newState = VIDEO_RUNNING;

            /* Remove video mute */
            NEXUS_SimpleVideoDecoder_GetSettings(pDecoder->hDecoder, &decoderSettings);
            decoderSettings.mute = false;
            NEXUS_SimpleVideoDecoder_SetSettings(pDecoder->hDecoder, &decoderSettings);
            goto flowingComplete;
        }
        goto stalledComplete;
    }

    /* Decoder is running */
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

        pDecoder->bIsStalled = TRUE;
        bStateChanged = TRUE;
        newState = VIDEO_STOPPED;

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

        pDecoder->videoStatus.state = newState;
        stStatusChange.video_state.state = newState;
        stStatusChange.change_mask = HDI_StateChange_eRunState;
        stStatusChange.xconnection = pDecoder->xconn;
        OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT, &stStatusChange, sizeof(stStatusChange));
    }

preStallComplete:
    pDecoder->hTimer = NTIMER_ScheduleTimer(DATAFLOW_TIMER_MS, Video_DataFlow_Callback, pDecoder, 0);

noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);
}

/****************************************************************************
    Fired when the source format being decoded changes
****************************************************************************/
static void Video_StreamChanged_Timer_Callback(void *context, int param)
{
	 BCMVIDEO_Decoder * pDecoder = (BCMVIDEO_Decoder *)context;

	 BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	 /* See if we're supposed to be decoding this format. If not, stop the decoder */
	 if (pDecoder->videoStatus.line_std_allowed == FALSE && pDecoder->bIsDecoding == TRUE)
	 {
		 /* Stop ASTM */
		 DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Video Stopped by Line Standard Allowed"));
		 //BCMASTM_Stop(BCMAstm_DecoderControl_Video);
		 Video_StopDecoder(pDecoder, NEXUS_VideoDecoder_ChannelChangeMode_eMute);
	 }

	 /* Adjust the Pan/Scan mode if necessary.
		NOTE: We need to look at the source content right now because auto pan/scan
		does not seem to be working correctly.
	 */
	 Video_SetAspectCorrectionMode(pDecoder);


	 BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);
}

static void Video_StreamChanged_Callback(void *context, int param)
{
    USHORT 							changeMask;
    HDI_STATUS 						hdiStatus;
    HDI_PL_VIDEO_STATUS_CHANGED_XT 	stStatusChange;
    BCMVIDEO_Decoder 				*pDecoder = (BCMVIDEO_Decoder *)context;

    if(pDecoder == NULL)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received param is NULL"));
        return;
    }

    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "StreamChanged"));

    if(OK != (hdiStatus = Video_GetVideoStatus(pDecoder, &(stStatusChange.video_state))))
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
        return;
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
        return;
    }
    /* Hold onto this new status */
    pDecoder->videoStatus = stStatusChange.video_state;

	NTIMER_ScheduleTimer(0, Video_StreamChanged_Timer_Callback, context, param);
}

/****************************************************************************
****************************************************************************/
static void Video_FirstPtsPassed_Callback(void *context, int param)
{
    BCMVIDEO_Decoder * pDecoder = (BCMVIDEO_Decoder *)context;

    if (pDecoder == NULL)
    {
    	DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "received param is NULL"));
        return;
    }

    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "pDecoder->videoStatus.state %d", pDecoder->videoStatus.state));

    if(pDecoder->videoStatus.state == VIDEO_RUNNING)
    {
        HDI_PL_VIDEO_STATUS_CHANGED_XT stStatusChange;

        stStatusChange.change_mask = HDI_StateChange_eRunState;
        stStatusChange.video_state = pDecoder->videoStatus;
        stStatusChange.xconnection = pDecoder->xconn;
        OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT, &stStatusChange, sizeof(stStatusChange));

#ifndef NEXUS_BCM_HDI_TWEAK
        /* If we're now running, let audio know */
        BCMAUDIO_VideoIsRunning(TRUE);
#endif //!NEXUS_BCM_HDI_TWEAK
    }
}

/****************************************************************************
    Called by our demux object when something video related has changed
****************************************************************************/
static void Video_DemuxChanged_Callback(void *context, int param)
{
    BCMVIDEO_Decoder *pDecoder;
    BCMVIDEO_Context *pHdiVideo = (BCMVIDEO_Context *)context;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "DemuxChanged"));

    if(pHdiVideo == NULL)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pHdiVideo is NULL"));
        return;
    }

    if(NULL == (pDecoder = &(pHdiVideo->decoder[param])))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "pDecoder is NULL"));
        return;
    }

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if(pDecoder->bIsStarted == FALSE)
    {
        /* Nothing to do */
        goto noErrComplete;
    }

    if(pHdiVideo->operatingMode != NORMAL_MODE)
    {
        /* Don't start the decoder now. Wait till we come out of standby */
        goto noErrComplete;
    }

    /* Driver is started, but we may not be decoding due to the line restrictions.
       Only stop the decoder if we're actually decoding
    */
    if(pDecoder->bIsDecoding == TRUE)
    {
        //Video_StopDecoder(pDecoder, NEXUS_VideoDecoder_ChannelChangeMode_eMute);  //TBD
    }
    /* Doesn't matter if this succeeds or not */
    //Video_StartDecoder(pDecoder); //TBD

noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);
}

/****************************************************************************
    Called by our demux object when something video related has changed
****************************************************************************/
static void Video_ProcessUserData(BCMVIDEO_Decoder * pDecoder, DEVICE_NO decoder, NEXUS_UserDataHeader *pHeader, uint8_t *pBuffer)
{
#define MAX_USER_DATA_TRANSFER            512

    VIDEO_USER_DATA type = -1;
    USHORT          picExtLen;
    UBYTE           picExt[8];
    VIDEO_USER_DATA_BUFFER  userDataBuffer;
    HDI_STATUS status;
    USHORT transferredDataSize, requestSize;

    if ((pHeader->type == NEXUS_UserDataType_eSeq) &&
        (pDecoder->userDataFlags.enableSeq))
        type = VIDEO_USER_DATA_1;
    else
    if ((pHeader->type == NEXUS_UserDataType_eGop) &&
        (pDecoder->userDataFlags.enableGOP))
        type = VIDEO_USER_DATA_2;
    else
    if ((pHeader->type == NEXUS_UserDataType_ePicture) &&
        (pDecoder->userDataFlags.enablePicture))
        type = VIDEO_USER_DATA_3;
    else
    if ((pHeader->type == NEXUS_UserDataType_eSei) &&
        (pDecoder->userDataFlags.enablePicture))
        type = VIDEO_USER_DATA_3;

    if(type != -1)
    {
        if ((pHeader->type  == NEXUS_UserDataType_ePicture) &&
            (pDecoder->userDataFlags.enablePictureCodingExt))
        {
            //picExtLen = 8;
            picExtLen = 0;      /* Wait until decoder reporting such information */

            /* Convert 2 32-bit picture extension values into an array of 8 bytes */
            picExt[0] = (pHeader->pictureCodingExtension[0] >> 0)  & 0xFF;
            picExt[1] = (pHeader->pictureCodingExtension[0] >> 8)  & 0xFF;
            picExt[2] = (pHeader->pictureCodingExtension[0] >> 16) & 0xFF;
            picExt[3] = (pHeader->pictureCodingExtension[0] >> 24) & 0xFF;
            picExt[4] = (pHeader->pictureCodingExtension[1] >> 0)  & 0xFF;
            picExt[5] = (pHeader->pictureCodingExtension[1] >> 8)  & 0xFF;
            picExt[6] = (pHeader->pictureCodingExtension[1] >> 16) & 0xFF;
            picExt[7] = (pHeader->pictureCodingExtension[1] >> 24) & 0xFF;
        }
        else
        {
            picExtLen = 0;
        }

        /* Break up data into chunks 512 bytes or less if necessary */
        transferredDataSize = 0;

        while(transferredDataSize < pHeader->payloadSize)
        {
            if((pHeader->payloadSize - transferredDataSize) > MAX_USER_DATA_TRANSFER)
                requestSize = MAX_USER_DATA_TRANSFER;
            else
                requestSize = pHeader->payloadSize - transferredDataSize;

            BKNI_Memset((void*)&userDataBuffer, 0, sizeof(VIDEO_USER_DATA_BUFFER));
            status = CORERequestVideoUserDataTransferXt (decoder, type, picExtLen,
                                                     requestSize, &userDataBuffer);

            if (status == OK)
            {
                /* Sanity check buffer space returned by Core */
                if(userDataBuffer.user_data.main_transfer_size != requestSize &&
                   (userDataBuffer.user_data.main_transfer_size + userDataBuffer.user_data.additional_transfer_size) != requestSize)
                {
                    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "CORERequestVideoUserDataTransferXt returned %d bytes when asking for %d",
                              userDataBuffer.user_data.main_transfer_size + userDataBuffer.user_data.additional_transfer_size,
                              requestSize));
                    break;
                }

                /* Sanity check buffer space returned by Core for picture extension */
                if(userDataBuffer.pict_coding_ext.main_transfer_size != picExtLen &&
                   (userDataBuffer.pict_coding_ext.main_transfer_size + userDataBuffer.pict_coding_ext.additional_transfer_size) != picExtLen)
                {
                    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "CORERequestVideoUserDataTransferXt returned %d bytes for picture extension when asking for %d",
                              userDataBuffer.pict_coding_ext.main_transfer_size + userDataBuffer.pict_coding_ext.additional_transfer_size,
                              picExtLen));
                    break;
                }

                /* Copy user data into Core's buffer, taking into consideration a buffer wrap */
                BKNI_Memcpy(userDataBuffer.user_data.write_p,
                            pBuffer + transferredDataSize,
                            userDataBuffer.user_data.main_transfer_size);
                if(userDataBuffer.user_data.additional_transfer_size > 0)
                {
                    BKNI_Memcpy(userDataBuffer.user_data.buffer_start_p,
                                pBuffer + transferredDataSize +
                                userDataBuffer.user_data.main_transfer_size,
                                userDataBuffer.user_data.additional_transfer_size);
                }

                if (picExtLen)
                {
                    /* Copy picture extension data into Core's buffer, taking into consideration a buffer wrap */
                    BKNI_Memcpy(userDataBuffer.pict_coding_ext.write_p,
                                picExt, userDataBuffer.pict_coding_ext.main_transfer_size);
                    if(userDataBuffer.pict_coding_ext.additional_transfer_size)
                    {
                        BKNI_Memcpy(userDataBuffer.pict_coding_ext.buffer_start_p,
                                    &(picExt[userDataBuffer.pict_coding_ext.main_transfer_size]),
                                    userDataBuffer.pict_coding_ext.additional_transfer_size);
                    }
                }
                status = COREVideoUserDataTransferredXt(decoder, type);
                if(status != OK)
                {
                    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "COREVideoUserDataTransferredXt returned %d", status));
				}
                transferredDataSize += requestSize;
            }
            else
            {
                DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "CORERequestVideoUserDataTransferXt returned %d", status));
                break;
            }
        }
    }
    else
    {
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Unknown user data type %d detected.", type));
    }
}

/****************************************************************************
    Fired when application userdata is available (userDataEnabled == true)
****************************************************************************/
static void Video_UserDataReady_Callback(void *context, int param)
{
    NEXUS_Error rc;
    DEVICE_NO decoder = param;
    BCMVIDEO_Decoder * pDecoder = (BCMVIDEO_Decoder *)context;

    //DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "UserDataReady"));

    if (pDecoder == NULL) {
        return;
    }

    /* process one whole userdata block per loop */
    while (1) {
        unsigned size0, size1 = 0;
        uint8_t *buffer0, *buffer1;
        NEXUS_UserDataHeader header;

        /* get the header */
        rc = NEXUS_VideoDecoder_GetUserDataBuffer(pDecoder->hDecoder, (void**)&buffer0, &size0);
        BDBG_ASSERT(!rc);
        if (!size0) break;

        if (size0 >= sizeof(header)) {
            /* we have the whole header, so now make sure we get the whole block */
            BKNI_Memcpy(&header, buffer0, sizeof(header));
            if (size0 < header.blockSize) {
                NEXUS_VideoDecoder_UserDataReadComplete(pDecoder->hDecoder, size0);
                rc = NEXUS_VideoDecoder_GetUserDataBuffer(pDecoder->hDecoder, (void**)&buffer1, &size1);
                BDBG_ASSERT(!rc);
            }
        }
        else {
            /* we didn't get the whole header. the next Get will wrap around and get the rest of the header and the whole block */
            BKNI_Memcpy(&header, buffer0, size0);
            NEXUS_VideoDecoder_UserDataReadComplete(pDecoder->hDecoder, size0);

            rc = NEXUS_VideoDecoder_GetUserDataBuffer(pDecoder->hDecoder, (void**)&buffer1, &size1);
            BDBG_ASSERT(!rc);

            BDBG_ASSERT(size0 + size1 >= sizeof(header));
            BKNI_Memcpy(((uint8_t*)&header)+size0, buffer1, sizeof(header)-size0);
        }

        /* guaranteed to have whole header and whole userdata block now. these asserts verify both the
        example app and the nexus implementation. */
        BDBG_ASSERT(size0 + size1 >= header.blockSize);
        BDBG_ASSERT(header.blockSize >= sizeof(header) + header.payloadSize);
        BDBG_ASSERT(header.blockSize % 4 == 0); /* 32 bit aligned */

        //BDBG_MSG(("UserDataReady : blockSize %d, payload %d", header.blockSize, header.payloadSize));

        /* only complete one userdata block at a time */
        if (size1 == 0) {
            BDBG_ASSERT(size0 >= header.blockSize);
            Video_ProcessUserData(pDecoder, decoder, &header, buffer1);

            NEXUS_VideoDecoder_UserDataReadComplete(pDecoder->hDecoder, header.blockSize);
        }
        else {
            BDBG_ASSERT(header.blockSize >= size0);
            Video_ProcessUserData(pDecoder, decoder, &header, buffer1);

            NEXUS_VideoDecoder_UserDataReadComplete(pDecoder->hDecoder, header.blockSize - size0);

        }
    }
}

/****************************************************************************
    Return currect state of teletext
****************************************************************************/
BOOLEAN
BCMVIDEO_IsTeletextEnabled(void)
{
    BOOLEAN RetValue;

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

    if (pHdiVideo->bTeletextStarted == TTXT_MODE_ON)
        RetValue = true;
    else
        RetValue = false;
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return RetValue;
}

/****************************************************************************
    Fired when every picture/frame can be decode
****************************************************************************/
static void Video_dataReady_Callback(void *context, int param)
{
    NEXUS_VideoDecoderExtendedStatus DecoderExtendedStatus;
    BCMVIDEO_Decoder * pDecoder = (BCMVIDEO_Decoder *)context;

    //BDBG_MSG(("DataReady decoder[%d]", param));
    if(pDecoder == NULL)
    {
        return;
    }

    if(pHdiVideo->bFrameTickEnable)
    {
        NEXUS_VideoDecoder_GetExtendedStatus(pDecoder->hDecoder, &DecoderExtendedStatus);
        /*I'm not sure if NDS want to know source tick or vidoe output tick. I guess it might be output video tick to check if outvideo format is correct*/
        if(DecoderExtendedStatus.interruptPolarity == NEXUS_PicturePolarity_eTopField
            || DecoderExtendedStatus.interruptPolarity == NEXUS_PicturePolarity_eFrame)
            COREVideoFrameTick();
    }
}



/*


*/
#define BSYNC_MPEG_STC_RATE     90000
#define BSYNC_PRECISION         4                                           /* calcs are done in 100's of us */
#define BSYNC_SEC_TO_TICK(x) ((x) * upow10(BSYNC_PRECISION))        /* converts from seconds to bsync precision level */
#define BSYNC_TICK_TO_SEC(x) ((x) / upow10(BSYNC_PRECISION))        /* converts from bsync precision level to seconds */
/* Without PR51273 fix*/
/*#define BSYNC_NUM_VSYNC_DELAY 2*/
/* With PR51273 fix*/
#define BSYNC_NUM_VSYNC_DELAY   4
#define BSYNC_VERT_REFRESH_RATE 50


/****************************************************************************

****************************************************************************/

static unsigned int upow10(unsigned int p)
{
    unsigned int i = 0;
    unsigned int m = 1;

    for (; i < p; i++)
    {
        m *= 10;
    }

    return m;
}

/****************************************************************************

****************************************************************************/
static int32_t Video_GetLipsyncDelay(void)
{
    uint32_t    uiSTCRate;
    uint32_t    uiStcDivisor;
    uint32_t    uiXVDSTCDivider;
    uint32_t    uiRAPSTCDivider;
    uint32_t    uiXvdPathDelay;

    /* This static function may not get used */
    BSTD_UNUSED(Video_GetLipsyncDelay);

    uiXvdPathDelay = BSYNC_SEC_TO_TICK(BSYNC_NUM_VSYNC_DELAY); /* bsync ticks /second */
    uiXvdPathDelay /= BSYNC_VERT_REFRESH_RATE; /* vsyncs / second */

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "XVD Scaled Delay: %ld STC ticks", uiXvdPathDelay));

    uiSTCRate		= BSYNC_MPEG_STC_RATE;
    uiStcDivisor 	= BSYNC_MPEG_STC_RATE / 1000;
    uiXVDSTCDivider = 2;
    uiRAPSTCDivider = 2;

    /* combine STC and bsync tick manipulations due to multiplicative overflow */
    uiXvdPathDelay *= (signed)BSYNC_TICK_TO_SEC(uiSTCRate);

    /* scale it to values accepted by avc video decoder */
    uiXvdPathDelay /= (signed)uiXVDSTCDivider;

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "uiXvdPathDelay = %lu", uiXvdPathDelay));

    return uiXvdPathDelay;
}

/****************************************************************************

****************************************************************************/
static HDI_STATUS Video_SetVideoStandard(VIDEO_STANDARDS standard)
{
    bool 						unChangedSize = true;
    HDI_STATUS					hdiStatus = OK;
    NxClient_DisplaySettings	displaySettings;

    NxClient_GetDisplaySettings(&displaySettings);

    /*Transform HDI video standard into Nexus video standard*/
    switch(standard)
    {
        case CS_PAL_BG:	displaySettings.format = NEXUS_VideoFormat_ePal;    break;
        case CS_PAL_I:  displaySettings.format = NEXUS_VideoFormat_ePalI;   break;
        case CS_PAL_N:	displaySettings.format = NEXUS_VideoFormat_ePalN;   break;
        case CS_SECAM:	displaySettings.format = NEXUS_VideoFormat_eSecam;	break;
        case CS_NTSC_M:	displaySettings.format = NEXUS_VideoFormat_eNtsc;   break;
        case CS_PAL_M:	displaySettings.format = NEXUS_VideoFormat_ePalM;   break;
        case CS_PAL_DK:	displaySettings.format = NEXUS_VideoFormat_ePalDK1; break;
        case CS_PAL_H:	displaySettings.format = NEXUS_VideoFormat_ePalH;   break;
        /*We need to check if this format is not really supported in Nexus and Magnum*/
        case CS_NTSC_625:
        case CS_SECAM_M:
        case CS_PAL_525:
        default:
            hdiStatus = HARDWARE_RESTRICTION;
            DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HARDWARE_RESTRICTION"));
            return(hdiStatus);
        break;
    }

    /* Check if Output OSD size will be changed or not*/
    switch(standard)
    {
        /*720*576*/
        case CS_PAL_BG:
        case CS_PAL_I:
        case CS_PAL_N:
        case CS_SECAM:
        case CS_PAL_DK:
        case CS_PAL_H:
		case CS_NTSC_625:
		{
			if((pHdiVideo->eVideoStandard == CS_NTSC_M) || (pHdiVideo->eVideoStandard == CS_PAL_M) ||
                (pHdiVideo->eVideoStandard == CS_PAL_525) || (pHdiVideo->eVideoStandard == CS_SECAM_M))
            {
            	unChangedSize = false;
			}
		}
		break;

        /*720*480*/
        case CS_NTSC_M:
        case CS_PAL_M:
        case CS_PAL_525:
        case CS_SECAM_M:
        {
            if((pHdiVideo->eVideoStandard != CS_NTSC_M) && (pHdiVideo->eVideoStandard != CS_PAL_M) &&
                (pHdiVideo->eVideoStandard != CS_PAL_525) && (pHdiVideo->eVideoStandard != CS_SECAM_M))
			{
                unChangedSize = false;
            }
        }
        break;

        default:
            hdiStatus = HARDWARE_RESTRICTION;
            return (hdiStatus);
        break;
    }

    /*Mute OSD, Remove Callback, Remove framebuffer and BSPCFG_GetVideoConfig if size is changed*/
    //BCMOSD_VideoStandard_Change(standard, true, unChangedSize); ayappanc TBD

    NxClient_SetDisplaySettings(&displaySettings);

    //BCMOSD_VideoStandard_Change(standard, false, unChangedSize); ayappanc TBD
    return(hdiStatus);
}

/****************************************************************************
    Limit the scale factor between input & output video window. This prevents
    the VDC from doing crazy things when we exceed the RTS bandwidth.

    Once we get updated RTS numbers, this limitation will no longer be necessary.
****************************************************************************/
static HDI_STATUS Video_CheckInputScale(NEXUS_Rect * inRect, NEXUS_Rect * outRect)
{
    uint32_t inHorzScale, inVertScale;

    /* Stub the function now that we know this is RTS. We'll leave it here for now,
       but it can be removed if it gets in the way
    */
//    return OK;

    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "%d,%d,%d,%d", inRect->x, inRect->y, inRect->width, inRect->height));
    /* Upscale cannot be any more than 133% */
    inHorzScale = outRect->width * 100 / inRect->width;
    inVertScale = outRect->height * 100 / inRect->height;

    if (inHorzScale > 133) {
        inRect->width = outRect->width * 3 / 4;
        if ((inRect->x + inRect->width) > pHdiVideo->videoWidth) {
            inRect->x -= ((inRect->x + inRect->width) - pHdiVideo->videoWidth);
        }
    }
    if (inVertScale > 133) {
        inRect->height = outRect->height * 3 / 4;
        if ((inRect->y + inRect->height) > pHdiVideo->videoHeight) {
            inRect->y -= ((inRect->y + inRect->height) - pHdiVideo->videoHeight);
        }
    }
    DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "%d,%d,%d,%d", inRect->x, inRect->y, inRect->width, inRect->height));

    return OK;
}

/****************************************************************************
    Figure out what the correct aspect correction mode should be
****************************************************************************/
static HDI_STATUS Video_SetAspectCorrectionMode(BCMVIDEO_Decoder * pDecoder)
{
    NEXUS_SurfaceClientSettings	windowSettings;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "return"));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

    /* We don't need to check the aspect ratio of the display. The VDC handles the mode
       switch for us automatically when we set it.
    */
	NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);

    if(pHdiVideo->pVideoConfig->bIsSimulDisplay)	//ayappanc TBD
    {
		NEXUS_DisplayModule_SetUpdateMode(NEXUS_DisplayUpdateMode_eManual);
    }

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
                /* If the display is 16:9 don't enable pan/scan because this will cause "zoom"
                   on 4:3 content. HDI4 doesn't support the concept of vertical pan/scan.
               	*/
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
							windowSettings.composition.clipRect		= position;
	                        windowSettings.composition.contentMode	= NEXUS_VideoWindowContentMode_ePanScan;
						}
						else
						{
							/*Manual Panning*/
							clipRect.y		= position.y;
							clipRect.height = position.height;
							clipRect.x		= ((position.width / 4) * pDecoder->ManualPanValue) / 100;
							clipRect.width	= (position.width * 3) / 4;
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
			windowSettings.composition.contentMode	= NEXUS_VideoWindowContentMode_eFull;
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

    if(pHdiVideo->pVideoConfig->bIsSimulDisplay)
    {
		NEXUS_DisplayModule_SetUpdateMode(NEXUS_DisplayUpdateMode_eAuto);	//ayappanc TBD
    }
    return OK;
}


static void Video_HotplugCallback(void *pParam, int iParam)
{
	NEXUS_HdmiOutputStatus hdmiStatus;
	NEXUS_HdmiOutputHandle hHdmi = pParam;

	printf("%d %s>>%s() - returned forcefully", __LINE__, __FILE__, __FUNCTION__); return 2;

	NEXUS_HdmiOutput_GetStatus(hHdmi, &hdmiStatus);

	if(hdmiStatus.connected)
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HDMI is connected"));

		if(pHdiVideo->pVideoConfig->bIsSimulDisplay)
		{
			if(!hdmiStatus.videoFormatSupported[pHdiVideo->pVideoConfig->eDefaultHdFormat])
			{
				DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "EDID tells that the connected monitor doesn't support 576P. Video might be abnormal"));
			}

			if(pHdiVideo->bSyncsEnabled)
			{
				NEXUS_Display_AddOutput(g_BspCfgHandles.hHdDisplay, NEXUS_HdmiOutput_GetVideoConnector(hHdmi));
			}
		}else
		{
			if(!hdmiStatus.videoFormatSupported[pHdiVideo->pVideoConfig->eDefaultSdFormat])
			{
				DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "EDID tells that the connected monitor doesn't support 576P. Video might be abnormal"));
			}

			if(pHdiVideo->bSyncsEnabled)
			{
				NEXUS_Display_AddOutput(g_BspCfgHandles.hSdDisplay, NEXUS_HdmiOutput_GetVideoConnector(hHdmi));
			}

		}
	}
	else
	{
		if(pHdiVideo->bSyncsEnabled)
		{
			if(pHdiVideo->pVideoConfig->bIsSimulDisplay)
			{
				NEXUS_Display_RemoveOutput(g_BspCfgHandles.hHdDisplay, NEXUS_HdmiOutput_GetVideoConnector(hHdmi));
			}
			else
			{
				NEXUS_Display_RemoveOutput(g_BspCfgHandles.hSdDisplay, NEXUS_HdmiOutput_GetVideoConnector(hHdmi));
			}
		}
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HDMI is disconnected"));
	}
	pHdiVideo->bHdmiHotPlug = hdmiStatus.connected;
}

/****************************************************************************
			HD Output Config
****************************************************************************/
HDI_STATUS	HDIEnableHDIOVideoWindowsXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN input_enable, BOOLEAN output_enable)
{
	NEXUS_Error 				rc;
	HDI_STATUS					hdiStatus = OK;
	NEXUS_Rect					outputRect;
	NEXUS_Rect					inputRect;
	BCMVIDEO_Decoder			*pDecoder;
	NEXUS_SurfaceClientSettings windowSettings;

	BOOLEAN bInputChanged = false;
	BOOLEAN bOutputChanged = false;

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, in %d, out %d", decoder, input_enable, output_enable));

	BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	if ( HDMI != port )
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv Port [%d] for SetHDIO OutputVideoWindow", port));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	if(((input_enable != TRUE) && (input_enable != FALSE)) ||
		((output_enable != TRUE) && (output_enable != FALSE)))
	{
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	pDecoder = &(pHdiVideo->decoder[decoder]);

	/* Validate condition */
	if(input_enable && (pDecoder->bInputIsSet == FALSE))
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HDIEnableIOVideoWindowsXt: NO_INPUT_WINDOW"));
		hdiStatus = NO_INPUT_WINDOW;
		goto errComplete;
	}

	if (output_enable && (pDecoder->bOutputIsSet == FALSE)) {
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HDIEnableIOVideoWindowsXt: NO_OUTPUT_WINDOW"));
		hdiStatus = NO_OUTPUT_WINDOW;
		goto errComplete;
	}

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "INFO: IN[%d] [%d] OUT[%d][%d]"
												,	pDecoder->bInputEnabled
												,	input_enable
												,	pDecoder->bOutputEnabled
												,	output_enable));

	/* See if the input window has changed */
	if (pDecoder->bInputEnabled != input_enable)
	{
		if(input_enable)
		{
			NEXUS_Rect	Rect;

			Rect = pDecoder->input;
			
			DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "<RSK> AR : Ip_Rect[%d:%d:%d:%d] Vid[W:%d-H:%d]"
														,	Rect.x
														,	Rect.y
														,	Rect.width
														,	Rect.height
														,	pHdiVideo ->videoWidth
														, 	pHdiVideo ->videoHeight));			
			if(((Rect.x + Rect.width) > pHdiVideo->videoWidth) || ((Rect.y + Rect.height) > pHdiVideo->videoHeight))
			{			
				/* With NEXUS, source clipping is handling by changing the scaler output,
				   so map the clipping coordinates into the coordinate space of the display
				*/
				inputRect.x		= pHdiVideo->videoWidth * (Rect.x) / HDI_MAX_WINDOW_SCALE;
				inputRect.y		= pHdiVideo->videoHeight * (Rect.y) / HDI_MAX_WINDOW_SCALE;
				inputRect.width	= pHdiVideo->videoWidth * (Rect.width) / HDI_MAX_WINDOW_SCALE;
				inputRect.height = pHdiVideo->videoHeight * (Rect.height) / HDI_MAX_WINDOW_SCALE;
			}
			else
				inputRect = pDecoder->input;			
		}
		else
		{
			inputRect.x 		= 0;
			inputRect.y 		= 0;
			inputRect.width 	= 0;
			inputRect.height	= 0;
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
			outputRect.x		= 0;
			outputRect.y		= 0;
			outputRect.width	= pHdiVideo->videoWidth;
			outputRect.height	= pHdiVideo->videoHeight;
		}
		bOutputChanged = true;
	}

	/* Store our new settings */
	pDecoder->bInputEnabled 	= input_enable;
	pDecoder->bOutputEnabled	= output_enable;

	if(bInputChanged || bOutputChanged)
	{
		if(pHdiVideo->pVideoConfig->bIsSimulDisplay)	//ayappanc TBD
		{
			NEXUS_DisplayModule_SetUpdateMode(NEXUS_DisplayUpdateMode_eManual);
		}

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
			goto errComplete;
		}
		if(pHdiVideo->pVideoConfig->bIsSimulDisplay)
		{
			NEXUS_DisplayModule_SetUpdateMode(NEXUS_DisplayUpdateMode_eAuto);	//ayappanc TBD
		}
	}

errComplete:
	BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

	return hdiStatus;
}

HDI_STATUS HDISetHDOutputVideoWindowXt(DEVICE_NO decoder, AV_PORT port, USHORT x, USHORT y, USHORT width, USHORT height)
{
	NEXUS_Rect			rect;
	HDI_STATUS			hdiStatus = OK;
	BCMVIDEO_Decoder	*pDecoder;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, Port %d, x %d, y %d, w %d, h %d", decoder, port, x, y, width, height));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

	if(width % 2)
	{
		width += 1;
	}

	if(height % 2)
	{
		height += 1;
	}
	BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	/* Validate the parameters */
	if(((x + width) > pHdiVideo->videoWidth) || ((y + height) > pHdiVideo->videoHeight))
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	pDecoder = &(pHdiVideo->decoder[decoder]);

	/* Set to full screen if width and height are 0 */
	if((width == 0) && height == 0)
	{
		x		= 0;
		y		= 0;
		width	= pHdiVideo->videoWidth;
		height	= pHdiVideo->videoHeight;
	}

	rect.x		= x;
	rect.y		= y;
	rect.width	= width;
	rect.height = height;

	pDecoder->output		= rect;
	pDecoder->bOutputIsSet	= TRUE;

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bOutputEnabled[%d] ", pDecoder->bOutputEnabled));

	if(pDecoder->bOutputEnabled)
	{
		NEXUS_Error 				rc;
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
			goto errComplete;
		}
	}

errComplete:
	BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

	return hdiStatus;
}

HDI_STATUS HDIMoveHDOutputVideoWindowXt(DEVICE_NO decoder, AV_PORT port, USHORT x, USHORT y, USHORT width, USHORT height, USHORT steps)
{
	BCMVIDEO_Decoder 	*pDecoder;
	HDI_STATUS 			hdiStatus = OK;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, x %d, y %d, w %d, h %d, s %d", decoder, x, y, width, height, steps));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

	BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	/* Validate the parameters */
	if((steps == 0) || ((x + width) > pHdiVideo->videoWidth) || ((y + height) > pHdiVideo->videoHeight))
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	pDecoder = &(pHdiVideo->decoder[decoder]);

	/* Set to full screen if width and height are 0 */
	if((width == 0) && (height == 0))
	{
		x		= 0;
		y		= 0;
		width	= pHdiVideo->videoWidth;
		height	= pHdiVideo->videoHeight;
	}

	pDecoder->bOutputIsSet = TRUE;

	if(pDecoder->bOutputEnabled == FALSE)
	{
		/* If output isn't enabled, save rect info*/
		pDecoder->output.x		= x;
		pDecoder->output.y		= y;
		pDecoder->output.width	= width;
		pDecoder->output.height = height;
		goto noErrComplete;
	}

	{
		int 		i;
		NEXUS_Rect	sOutput;
		int32_t 	diffArray[4],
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

		int8_t	x_dir;
		int8_t	y_dir;
		int8_t	w_sizing;
		int8_t	h_sizing;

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

		x_dir		= (pDecoder->output.x>x)? -1: 1; /* -1: window moving toward left; 1: toward right */
		y_dir		= (pDecoder->output.y>y)? -1: 1;
		w_sizing	= (pDecoder->output.width>width)? -1:1; /* -1: getting smaller; 1: getting bigger */
		h_sizing	= (pDecoder->output.height>height)? -1:1;

		/* Start from previous window */
		sOutput = pDecoder->output;

		for(i = 0; i < steps; i++)
		{
			/* Rounding errors could cause us to not hit our target. Look for the last step and correct here */
			if (i == (steps - 1))
			{
				sOutput.x		= x;
				sOutput.y		= y;
				sOutput.width	= width;
				sOutput.height	= height;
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
				NEXUS_Error 				rc;
				NEXUS_SurfaceClientSettings windowSettings;

				NEXUS_SurfaceClient_GetSettings(g_BspCfgHandles.hHdVideoSurfaceClient, &windowSettings);
				windowSettings.composition.position = sOutput;

				if(NEXUS_SUCCESS != (rc = NEXUS_SurfaceClient_SetSettings(g_BspCfgHandles.hHdVideoSurfaceClient,
																			&windowSettings)))
				{
					DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_SurfaceClient_SetSettings error %d", rc));
					hdiStatus = NOT_OK;
					goto errComplete;
				}
			}

			if((sOutput.x == x) && (sOutput.y == y) && (sOutput.width == width) && (sOutput.height == height))
			{
				break;
			}
		} /* End of for-loop */
		pDecoder->output = sOutput;
	}

errComplete:
noErrComplete:
	BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

	return hdiStatus;
}

HDI_STATUS HDIGetHDVideoStatusXt(	DEVICE_NO		decoder,
								  	AV_PORT 		port,
									HD_RESOLUTION 	* resolution,
    								ASPECT_RATIOS 	* aspect_ratio,
    								VIDEO_SCAN_MODE * scan_mode)
{
	HDI_STATUS			hdiStatus = OK;
	VIDEO_STATUS		stVideoStatus;
	BCMVIDEO_Decoder	*pDecoder;
	NEXUS_VideoDecoderStreamInformation vidoeStreamInformation;

	BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
		goto errComplete;
	}

	if((resolution == NULL) || (aspect_ratio == NULL) || (scan_mode == NULL))
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Out param v_status_p is NULL"));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	pDecoder = &(pHdiVideo->decoder[decoder]);

	/* Clear out the structure before we start filling it in */
	BKNI_Memset(resolution, 0x00, sizeof(*resolution));
	BKNI_Memset(aspect_ratio, 0x00, sizeof(*aspect_ratio));
	BKNI_Memset(aspect_ratio, 0x00, sizeof(*aspect_ratio));

	NEXUS_SimpleVideoDecoder_GetStreamInformation(pDecoder->hDecoder, &vidoeStreamInformation);

	resolution->horizontal	= vidoeStreamInformation.sourceHorizontalSize;
	resolution->vertical	= vidoeStreamInformation.sourceVerticalSize;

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
		case NEXUS_AspectRatio_e221x1:		   /* 2.21:1 */
		case NEXUS_AspectRatio_e15x9:		   /* 15:9 */
			DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Look into if this ARC[ARC : %d] can be a 16X9", vidoeStreamInformation.aspectRatio));
		case NEXUS_AspectRatio_e16x9:
			aspect_ratio = AR16_9;
		break;

		case NEXUS_AspectRatio_eSar:
		{
			/*To avoid Crash when sampleAspectRatioY is 0 or displayVerticalSize is 0*/
			if (vidoeStreamInformation.sampleAspectRatioY != 0 && vidoeStreamInformation.sourceVerticalSize != 0)
			{
				uint32_t PixelAspectRatio	= 0;
				uint32_t SizeAspectRatio	= 0;
				uint32_t SourceAspectRatio	= 0;
				/*	SourceAspectRatio = PixelAspectRatio*SizeAspectRatio
					PixelAspectRatio can get from sampleAspectRatioX/sampleAspectRatioY.
					SizeAspectRatio can get from displayHorizontalSize/displayVerticalSize*/

				/*To avoid float number, mutiply 100 for X and displayHorizontalSize*/
				PixelAspectRatio	= (vidoeStreamInformation.sampleAspectRatioX * 100) / vidoeStreamInformation.sampleAspectRatioY;
				SizeAspectRatio 	= (vidoeStreamInformation.sourceHorizontalSize * 100) / vidoeStreamInformation.sourceVerticalSize;
				SourceAspectRatio	= (PixelAspectRatio*SizeAspectRatio + 50) / 100;

				if(SourceAspectRatio > THRESHOLD_ARC_4_3_16_9)
				{
					aspect_ratio = AR16_9;				}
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
			/* Will we ever see any of the other ratios? */
//			pVideoStatus->state = VIDEO_ERROR;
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

errComplete:
	BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

	return hdiStatus;
}

HDI_STATUS HDISetHDTVAspectRatioXt(DEVICE_NO decoder,AV_PORT port, ASPECT_RATIOS ratio)
{
    NEXUS_Error					rc;
    HDI_STATUS 					hdiStatus = OK;
    BCMVIDEO_Decoder 			*pDecoder;
	NxClient_DisplaySettings	displaySettings;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, ratio %d", decoder, ratio));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, ratio %d", decoder, ratio));

    if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
        hdiStatus = PARAMETER_ERROR;
        goto errComplete;
    }

    pDecoder = &(pHdiVideo->decoder[decoder]);

    if(pDecoder->hd_tvAspectRatio == ratio)
    {
        /* Nothing to do */
        hdiStatus = OK;
        DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "already in the same format current %d, received %d", pDecoder->tvAspectRatio, ratio));
        goto noErrComplete;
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
                goto errComplete;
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
                goto errComplete;
            }
        }
        break;

        default:
            hdiStatus = PARAMETER_ERROR;
            goto errComplete;
    }

    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Set AspectRatio[%d]", displaySettings.aspectRatio));

    if(NEXUS_SUCCESS != (rc = NxClient_SetDisplaySettings(&displaySettings)))
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NxClient_SetDisplaySettings error %d", pDecoder->tvAspectRatio, rc));
        hdiStatus = NOT_OK;
        goto errComplete;
    }

    pDecoder->hd_tvAspectRatio = ratio;

    //Video_SetAspectCorrectionMode(pDecoder);

errComplete:
noErrComplete:
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}

/******************************************************************************
    Allows the CORE to control aspect ratio correction
******************************************************************************/
HDI_STATUS HDIEnableHDLetterPillarboxXt(DEVICE_NO decoder, AV_PORT port, BOOLEAN letterbox_mode, BOOLEAN pillarbox_mode)
{
	HDI_STATUS			hdiStatus = OK;
	BCMVIDEO_Decoder	*pDecoder;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, letterbox_mode %d, pillarbox_mode %d", decoder, letterbox_mode, pillarbox_mode));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

	BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	if(OK != (hdiStatus = BCMVIDEO_IsEnabledAVDevice(decoder)))
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
		goto errComplete;
	}

	if((letterbox_mode != TRUE) && (letterbox_mode != FALSE))
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	pDecoder = &(pHdiVideo->decoder[decoder]);

	if(pDecoder->bLetterboxEnabled == letterbox_mode)
	{
		/* Nothing to do */
		DBG_WRN_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "No change in settings"));
		goto noErrComplete;
	}

	pDecoder->bLetterboxEnabled = letterbox_mode;
	pDecoder->bPillarboxEnabled	= pillarbox_mode;

	Video_SetAspectCorrectionMode(pDecoder);

errComplete:
noErrComplete:
	BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

	return hdiStatus;
}

HDI_STATUS HDISetHDInputVideoWindowXt(DEVICE_NO decoder, AV_PORT port, USHORT pan_horz, USHORT pan_vert, USHORT width, USHORT height)
{
	NEXUS_Rect			rect;
	HDI_STATUS			hdiStatus = OK;
	BCMVIDEO_Decoder	*pDecoder;

#ifdef ENABLE_AR_AUTO_MODE
    /* forced ar and df as auto in init, hence return it */
    DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld, panh %d, panv %d, w %d, h %d", decoder, pan_horz, pan_vert, width, height));
    return OK;
#endif //ENABLE_AR_AUTO_MODE

	BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	if(BCMVIDEO_IsValidAVDevice(decoder) != OK)
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "decoder number %d exceeds max number of decoders", decoder));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	/* Validate the parameters */
	if(((pan_horz + width) > HDI_MAX_WINDOW_SCALE) || ((pan_vert + height) > HDI_MAX_WINDOW_SCALE))
	{
		DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR"));
		hdiStatus = PARAMETER_ERROR;
		goto errComplete;
	}

	pDecoder = &(pHdiVideo->decoder[decoder]);

	/* With NEXUS, source clipping is handling by changing the scaler output,
	   so map the clipping coordinates into the coordinate space of the display
	*/
	rect.x		= pHdiVideo->videoWidth * pan_horz / HDI_MAX_WINDOW_SCALE;
	rect.y		= pHdiVideo->videoHeight * pan_vert / HDI_MAX_WINDOW_SCALE;
	rect.width	= pHdiVideo->videoWidth * width / HDI_MAX_WINDOW_SCALE;
	rect.height = pHdiVideo->videoHeight * height / HDI_MAX_WINDOW_SCALE;

    rect.x		= pan_horz ;
    rect.y		= pan_vert;
    rect.width	= width;
    rect.height = height;

	pDecoder->input 		= rect;
	pDecoder->bInputIsSet	= TRUE;

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "InputEnabled %d",pDecoder->bInputEnabled));

	if(pDecoder->bInputEnabled)
	{
		NEXUS_Error 				rc;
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
			goto errComplete;
		}
	}

errComplete:
	BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

	return hdiStatus;
}

HDI_STATUS HDIReserveHDPortXt(DEVICE_NO decoder,AV_PORT port,BOOLEAN reserve)
{
    HDI_STATUS	hdiStatus = OK;

    BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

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
    BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

    return hdiStatus;
}


HDI_STATUS HDISetHDResolutionXt(DEVICE_NO decoder,AV_PORT port,HD_RESOLUTION * resolution,VIDEO_SCAN_MODE scan_mode)
{
	NxClient_DisplaySettings 	stDisplaySettings;
	HDI_STATUS					HdiStatus = OK;
	NEXUS_Error					nerror;
	int loopcount = 0;

	BKNI_AcquireMutex(pHdiVideo->hVideoMutex);

	DBG_MSG_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Resol H[%d] V[%d] SRat[%d] ScanMod[%d]"
													,	resolution->horizontal
													,	resolution->vertical
													,	resolution->scan_rate
													,	scan_mode));

    if (resolution->vertical > 1080)
    {
        DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Denc Standard and display resolution not possible for Resolutions greater than 1080p"));
		HdiStatus = NOT_OK;
		goto errComplete;
    }

	/* display settings */
	NxClient_GetDisplaySettings(&stDisplaySettings);

	if((resolution->horizontal == 720) && (resolution->vertical == 576))
    {
    	/*576p*/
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
    	/*720p*/
        if(scan_mode == PROGRESSIVE)
        {
			stDisplaySettings.format = NEXUS_VideoFormat_e720p;
        }
    }
    else if((resolution->horizontal == 1920) && (resolution->vertical == 1080))
    {
    	/*1080p*/
        if(scan_mode == PROGRESSIVE)
        {
        	stDisplaySettings.format = NEXUS_VideoFormat_e1080p;
        }
        else
        {
        	stDisplaySettings.format = NEXUS_VideoFormat_e1080i;
        }
    }
    else if((resolution->horizontal == 640) && (resolution->vertical == 480) &&
        (scan_mode == PROGRESSIVE))
    {
        stDisplaySettings.format = NEXUS_VideoFormat_eVesa640x480p60hz;
    }
    else if((resolution->horizontal == 720) && (resolution->vertical == 480))
    {
        if(scan_mode == PROGRESSIVE)
        {
			stDisplaySettings.format = NEXUS_VideoFormat_e720p;
        }
    }
    else if((resolution->horizontal == 720) && (resolution->vertical == 483) &&
          (scan_mode == PROGRESSIVE))
    {
        stDisplaySettings.format = NEXUS_VideoFormat_e720x483p;
    }
    else
    {
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv. Resol H[%d] V[%d] SRat[%d] ScanMod[%d]-PAL"
													,	resolution->horizontal
													,	resolution->vertical
													,	resolution->scan_rate
													,	scan_mode));
		stDisplaySettings.format = NEXUS_VideoFormat_ePal;
    }

	stDisplaySettings.hdmiPreferences.followPreferredFormat = 1;

	nerror = NxClient_SetDisplaySettings(&stDisplaySettings);

	if (NEXUS_SUCCESS != nerror)
	{
    	DBG_ERR_VIDEO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv. Resol ERR[%d] H[%d] V[%d] SRat[%d] ScanMod[%d]"
    												,	nerror
													,	resolution->horizontal
													,	resolution->vertical
													,	resolution->scan_rate
													,	scan_mode));
		HdiStatus = NOT_OK;
		goto errComplete;
	}


errComplete:
	BKNI_ReleaseMutex(pHdiVideo->hVideoMutex);

	return HdiStatus;
}

