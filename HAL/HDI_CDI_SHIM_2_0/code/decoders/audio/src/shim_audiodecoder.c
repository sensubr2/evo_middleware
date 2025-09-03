/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_audiodecoder.c
*  Author               :
*  Originated          :  1/11/2008
*
*  Description         :  Implementation of audio decoder module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:                                    $
*  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 1 2008 19:09:29   $
*******************************************************************************/
/*
CQ=>ULive00607259 - Audio loss upon language change on Dobly service -audio decoder client state m/c updated properly while configuring the decoder
CQ=>ULive00621527 - SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00609749 - Clone of 446327 [Handilng runtime errors from MS] v1.17
CQ=>ULive00467166 - Add the support for AC3+ decoding in shim - v1.18
CQ=>ULive00680585 - Video freeze observed while performing RB Playback & playback of recorded content crashes v1.22.5
CQ=>ULive00476450 - Shim has to use cdi proxy for polling on audio and video decoders v1.35
CQ=>ULive00691032 - DR_HDPVR_#21: Video & Audio of Actve English app is not in sync and narration missing v1.38
CQ=>ULive00692954 - DR_HDPVR_#27: Narration missing in Actve Stories and falls to last viewed channel v1.38
CQ=>ULive00696364 - Audio in games is not looping v1.39
CQ=>ULive00764403 - AV loss on Recorded content and on Live Services on playback of recorded events from My Recordings banner--v1.49
CQ=>ULive00766589 - Incorrect typecast is used for the audio capabilities v1.50
CQ=>ULive00778651 - When DOLBY TB11 recommendation enabled, SPDIF attenuation parameters are not retained properly--v1.59
CQ=>ULive00750311 - Audio loss upon performing Standby in-out on enhanced interactive services - v1.64
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00854091 - [Customer] No Audio is heard for few BAT radio services like Number one, Show Radya, Radyo 5. v1.75
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89
CQ=>ULive00879890 - CDI Issue 15 updates in SHIM 2.0 - v1.91
CQ=>ULive00574365 - CDI Includes Issue 16  Support implementation on SHIM - v1.92
CQ=>ULive00954450 - Porting the NonTS playback related changes from dev baseline to MainStream v1.95
CQ=>ULive00958381 - CLONE of 958377: [ASTRO_Phase5A_IPPVR] Dolby Digital Audio is not decoded v1.98
Changes done to remove warning - v2.07
CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10
CQ=>ULive01105974 : On signal status screen STB should play Beep tone based on the signal strength. - v2.25
CQ=>ULive00998993 - NonTS playback not working v2.34
CQ=>ULive01120508 - porting to main the linear volume control for all audio output devices v2.35
CQ=>ULive01117729 - Support for new HDI API [HDIPlaySoundFileInLoop] in SHIM2.0, warning removal - v2.36
CQ=>ULive01121669 - [IL] - Audio Loss on all the channels after a specific Interactive Exit - v2.38
CQ=>ULive01137027 - remove misleading loglevels v2.45
CQ=>ULive01146789 - Audio tone sound issue in signal strength screen - v2.53
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive00307437 - CLONE of 1122721: [Phase2 VOD version-1.1.0, epg rel - 1.0.7.1] Audio loss in VOD assets when launched from DD+ or DD service - v2.56, v2.58
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01294022 - Xdebug support of Open, Close and IOCTL for SHIM subcomponents - vCI_230
CQ=>ULive01461778 ->Changes to support Dolby TB 11 audio level matching across outputs. CI_252
CQ=>ULive01477495 - CLONE of 1477493: [Oslo][MF][IP]-Audio loss seen for 4 to 5 seconds initially on playing back Live Paused content. - CI_280
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01461778-Changes to support Dolby TB 11 audio level matching across outputs. CI_294
CQ=>ULive01487465 - removing klocwork warnings CI_300
CQ=>ULive01714479 -Changes for providing Volume Control whenever SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING switch is enabled CI_323
CQ=>ULive01295680 - [Stress Test] AV loss is observed in all Channels with <Channel zap - 15 secs, pause - 10 secs, play, channel change> scenario CI_331
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01741115 - DOLBY to stereo.Initially no audio. It is heard after the volume is increased or decreased  through Volume key in RCU CI_374
CQ=>ULive01750315 - TB11 Recommendation support for Level Matching for Bharti CI_385
CQ=>ULive01750533-Implement HTTP Smooth Streaming(HSS) feature support CI_387
CQ=>ULive01752424 - Handling of Audio files greater than Audio rate buffer size - CI_388
CQ=>ULive01756222 - Changes to handle the setting of attenuation for TB11 Level Matching when the encoded type is MPEG4 to AAC CI_395
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=>ULive01486621- Using this CQ to fix an issue to calculate mixer attenuation in case of MPEG2_AAC and MPEG4_AAC
CQ=> ULive01916756- Live streaming support for both Gateway server STB and IP Client STB CI_408
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_503
CQ=>ULive02093322-Cdi Issue 21 changes for audio setup CI_505,511
CQ=>ULive02252378 -To set the correct attenuation when the user preference is PCM CI_518
CQ=>ULive02324128 - [Samsung_Reported]Loud audio is heard in composite & component O/P when vol is set to 0, put the box to standby in & out CI_528
CQ=>ULive02394762: [AJS][PIP] Box crashes while swapping Primary and PIP av components
CQ=>CSCux79563-Box crashes at boot up

*/
#include "shim_output.h"
#include "shim_decoder.h"
#include "shim_audiodecoder.h"
#include "shim_digitaloutlet.h"
#include "shim_spdif.h"
#include "ms.h"
#include "shim_ip.h"
#ifdef IP_FRONTEND_SUPPORTED
#include "ipfrontend.h"
#endif
#include "shim_mswrapper.h"
#include <audiomixer.h>
#include "shim_debug.h"
#include "shim_proc_hndlr.h"
#include "drvdemux.h"
#include "hdishim_av.h"
#include "hdishim_transcoder.h"
#include "shim_audioout.h"
#ifdef FEATURE_HWESP
#include "drvesprocessor.h"
#endif /* FEATURE_HWESP */
#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif  /*ENABLE_LP64_SUPPORT */
#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(ADEC_SHIM)
XDEBUG_DEFINE_FILE("shim_audiodecoder.c", ADEC_SHIM)
static const char *shim_ver = "ADEC_SHIM 2.0";
SHIM_XDebugLog(audio,ADEC_SHIM)
#endif

/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
SHIM_AUDIO_DECODER gAudioDecoder[MAX_NO_AUDIO_DECODER];
#ifdef AUDIO_OUT_PUT_SUPPORTED
extern SHIM_AUDIO_OUTPUT gAudioOutput;
#endif
/*shim polls thorugh CDI proxy*/
extern OS_EVENT *SHIM_DECODER_QUEUE;
extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[];

   ULONG f_audio_clip_bytes; /* To store the audio clip bytes to be played*/
   UBYTE *f_audio_sample; /* To store the address of the audio sample to be played */
   ULONG f_loop_count_of_audio_clip; /* To store the count of number of times the audio clip is to be played */
   ULONG audio_bytes_written = 0;
   UBYTE *temp_audio_sample = NULL;
   
#ifdef SHIM_ENABLE_DAI_SDK_SWESP
static bool is_audio_configure_pending = FALSE;
#endif/* SHIM_ENABLE_DAI_SDK_SWESP */
/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);
#endif /* IP_FRONTEND_SUPPORTED, SHIM_MEMORY_FRONDEND_SUPPORTED)*/

#ifdef SHIM_TRANSCODING_FEATURE
extern int  SHIM_GetTranscoderNumber(XCONNECTION xconn);
extern HDI_STATUS SHIM_UpdateTrancoderStatus( int Transcoder, TRANSCODING_DEVICES TranscodingDevice,ENCODER_STATES encStates,MUXER_STATES muxerStates );
#endif/*SHIM_TRANSCODING_FEATURE*/

#ifdef SHIM_USBCAM_DEVICE_SUPPORT
extern BOOLEAN SHIM_IsUsbCamPlayback(  XCONNECTION xconn );
#endif

static HDI_STATUS SHIMRestoreServiceAudio (DEVICE_NO decoder );


HDI_STATUS SHIMInitializeAudioDecoder(void);
HDI_STATUS SHIMCloseAudioDecoderDevice(void);
void SHIMGetAudioProperties(uint32_t  encodedFormat,AUDIO_STATUS *pAudioState);
HDI_STATUS SHIMSetupAudioDecoder(int decoder);
HDI_STATUS SHIMConfigureAudioFormat(DEVICE_NO decoder,uint32_t encodedFormat, uint32_t streamFormat);
HDI_STATUS SHIMConfigureAudioDecoder(int decoder);
HDI_STATUS SHIMStartAudioDecoder(int decoder);
HDI_STATUS SHIMStopAudioDecoder(int decoder);
#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS SHIMAttachAudioDecoderToClocksync(int decoder,intptr_t clocksync);
#else
HDI_STATUS SHIMAttachAudioDecoderToClocksync(int decoder,int clocksync);
#endif /*ENABLE_LP64_SUPPORT*/
HDI_STATUS SHIMGetAudioDecoderState(DEVICE_NO decoder, AUDIO_STATE *audioDecState);
HDI_STATUS SHIMGetAudioDecoderName(int decoder, char *name);
void audiodecoder_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);
HDI_STATUS playBackStopAudioDecoderXt(XCONNECTION xcon);
HDI_STATUS SHIMHandleAudioDecoderEvents(int decoder,int events);
HDI_STATUS SHIMAudioDecoderSubscribeEvents(DEVICE_NO decoder, int events );
void SHIMAudioDecoderEventHandler(int h_device, void * p_user_data, int events);
HDI_STATUS SHIMSaveAudioESfilterConfig(DEVICE_NO decoder,
                                        int es_filter_fd,
                                        DemuxElementaryfilter demux_elementry_filter);
HDI_STATUS SHIMStopAudioXt(DEVICE_NO decoder);
HDI_STATUS SHIMStartAudioXt(DEVICE_NO decoder);
HDI_STATUS SHIMAODownMixControl(int audiomixer,uint32_t control);
int CountTranscodeOutputFormats(uint32_t Formats);
HDI_STATUS SHIMGetTranscodeCapsEx(int decoder, uint32_t  transcodeOutputFormats);
HDI_STATUS SHIMWriteAudiodata(int audio_fd, UBYTE *audio_sample,ULONG number_of_bytes);

extern HDI_STATUS SHIMGetDecoderXConnection(DEVICE_NO decoder,XCONNECTION *pXConnection);

extern char *decoder_state_to_string(SHIM_DECODER_STATES state);
#ifdef IP_FRONTEND_SUPPORTED
extern HDI_STATUS getIPFEConfiguredMode(int dev_no, unsigned long *mode);
#endif
extern SHIM_SPDIF_FORMATTER  gSPDIFDevice[SHIM_CONFIG_NUM_SPDIF_DEVICES];
extern bool IsPidSet(DEVICE_NO device_no, UBYTE decoder);

extern HDI_STATUS SHIMsetSpdifDefaultAttenuationOffset(int idx,int16_t attenuation_offset);
extern HDI_STATUS SHIMsetAudioMixerattenuationOffset(int audiomixer,int port,int attenuation_offset);

extern XCONNECTION SHIM_GetDummyXconnetion ( PRODUCER_DEV_TYPE devtype,DEVICE_NO prod_device,XCONNECTION xconnection );

extern HDI_STATUS SHIMSetDigitalAudioLevels(BYTE left_level, BYTE right_level);

#define DOLBY_TB11_RECOMMENDATION_DEFAULT_VALUE_IN_DB 11 /*default value defined to TB11 2007 recommendation*/
#define DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR   100 /*factor to be multiplied with the TB11 value given in DB in the configuration*/

#ifndef SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB
#define SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB 8
#endif

#ifdef SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING
extern uint8_t SHIM_GetSPDIFIndexbyOutput(DIGITAL_AUDIO_OUTPUT output);
ULONG g_user_set_mode;
#endif

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
extern bool SHIM_SwtspIsDolbyAudioDecodingSupported (void);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

/******************************************************************************
 * Function:      AudioDecoderInit()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will initialize/reset the audio decoder variables.
 ******************************************************************************/
HDI_STATUS SHIMInitializeAudioDecoder(void)
{
    int i;
    PROC_REGISTRY p = {"audiodecoder", audiodecoder_proc_read_handler,DEFAULT_PROC_BUFFER};
    HDI_STATUS retval=OK;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");

    /* Register with the proc interface an handler to the audio decoder device */
    retval |= proc_register_hndlr(&p);

    for (i=0;i<MAX_NO_AUDIO_DECODER; ++i)
    {
        /* Create a semaphore to protect the audio decoder device */
        if(( gAudioDecoder[i].sem=OSSemCreate(1))==NULL)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to create semaphore for audio decoder %d",i);
            retval=NOT_OK;
            break;
        }
        else
        {
            /* Initialize the audio decoder data structures to the default values */
            gAudioDecoder[i].fd=-1;
            gAudioDecoder[i].config.streamFormat = STREAM_FORMAT_MPEG_PES;
            gAudioDecoder[i].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG;
            gAudioDecoder[i].config.source = AUDIO_DECODER_INPUT_DEMUX;
            gAudioDecoder[i].config.streamId=AUDIO_DECODER_IGNORE_ID;

            if( (gAudioDecoder[i].capsEx.version & AUDIO_DECODER_CAP_V5 )&&(( AudioDecoderCapsV5 *)(gAudioDecoder[i].capsEx.capability))->features & AUDIO_DECODER_FEATURE_SECURE_PIPELINE )
            {
                gAudioDecoder[i].configEx3.encodedFormat = gAudioDecoder[i].config.encodedFormat;
                gAudioDecoder[i].configEx3.streamId = gAudioDecoder[i].config.streamId;
                gAudioDecoder[i].configEx3.source = AUDIO_DECODER_INPUT_MEMORY;
                gAudioDecoder[i].configEx3.streamFormat = STREAM_FORMAT_MPEG_ES;
                gAudioDecoder[i].configEx3.pipelineMode=AUDIO_DECODER_PIPELINE_MODE_SECURE;
                gAudioDecoder[i].configEx3.destMemoryRegion=AUDIO_DECODER_APPLICATION_USE_SECURE;
            }

            gAudioDecoder[i].bIsSecure = false;
            gAudioDecoder[i].bIsCapableSecurePipeline = false;

            gAudioDecoder[i].state = SHIM_DECODER_CLOSED;
            gAudioDecoder[i].bPlayingFromMemory = FALSE;
            gAudioDecoder[i].mode=-1;
            gAudioDecoder[i].core_started_decoder=FALSE;
            gAudioDecoder[i].audio_esfilter_fd=-1;
            gAudioDecoder[i].audio_esfilter_config.filterMode=0;
            gAudioDecoder[i].audio_esfilter_config.streamType=0;
            gAudioDecoder[i].audio_esfilter_config.outputDevice.length=0;
            gAudioDecoder[i].audio_esfilter_config.outputDevice.name=MALLOC(50);
            if (NULL == gAudioDecoder[i].audio_esfilter_config.outputDevice.name)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Malloc failed");
                retval = NOT_OK;
                break;
            }
            memset(gAudioDecoder[i].audio_esfilter_config.outputDevice.name,0,50);

            gAudioDecoder[i].transcodecapsEx = NULL;
            gAudioDecoder[i].curr_transcode_output_format = 0;



        }
    }

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      SetupAudioDecoder
 * Inputs:        decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function opens the audio decoder device and retrieves its caps.
 ******************************************************************************/
void SHIMGetAudioProperties(uint32_t  encodedFormat,AUDIO_STATUS *pAudioState)
{
    /* Currently core is not interested in the changed parameters, it is just interested in the status */
    if (encodedFormat == AUDIO_DECODER_ENCODED_AC3 ||
        encodedFormat ==  AUDIO_DECODER_ENCODED_AC3_PLUS)
    {
        pAudioState->standard_id = AC3;
        pAudioState->parameters.ac3_status.sample_rate_code = 0x00;
        pAudioState->parameters.ac3_status.frame_rate_code = 0x00;
        pAudioState->parameters.ac3_status.audio_coding_mode = 0x00;
        pAudioState->parameters.ac3_status.bit_stream_mode = 0x00;
    }
    else /* MPEG */
    {
        pAudioState->standard_id = MPEG;
        pAudioState->parameters.mpeg_status.layer = 0x02;
        pAudioState->parameters.mpeg_status.bitrate_index = 0x00;
        pAudioState->parameters.mpeg_status.sampling_frequency = SAMPLING_44_1;
        pAudioState->parameters.mpeg_status.mode = STEREO_MODE;
        pAudioState->parameters.mpeg_status.emphasis = EMPHASIS_NONE;
    }
}

/******************************************************************************
 * Function:      SHIMCloseAudioDecoderDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the Audio Decoder device.
 ******************************************************************************/
HDI_STATUS SHIMCloseAudioDecoderDevice(void)
{
    HDI_STATUS usRetVal=OK;
	int i;

    for(i = 0; i < MAX_NO_AUDIO_DECODER; ++i)
    {
        usRetVal = AUDIODECODER_CLOSE(gAudioDecoder[i].fd);
        if(usRetVal != 0)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close Audio Decoder Device ");
    		usRetVal = NOT_OK;
        }
        else
        {
            gAudioDecoder[i].fd = -1;
    		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED Audio Decoder Device Successfully");
        }
    }
    return usRetVal;
}


/******************************************************************************
 * Function:      SHIMSetupAudioDecoder
 * Inputs:        decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function opens the audio decoder device and retrieves its caps.
 ******************************************************************************/
HDI_STATUS SHIMSetupAudioDecoder(int decoder)
{
    HDI_STATUS retval=OK;
    int rval;
    uint32_t version;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d",decoder);

    do
    {
        sprintf(gAudioDecoder[decoder].devName, "%s%d", AUDIO_DECODER_DEVICE_X, decoder);
        if ((gAudioDecoder[decoder].fd = AUDIO_DECODER_OPEN(gAudioDecoder[decoder].devName, flags)) == -1)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Can't open audio decoder device (%s). errno = %d ", gAudioDecoder[decoder].devName, errno);
            retval=NOT_OK;
            break;
        }

        gAudioDecoder[decoder].state = SHIM_DECODER_OPENED;

 	  if( NULL == gAudioDecoder[decoder].capsEx.capability )
	  {
        rval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_GET_CAPS_EX_VERSIONS,&version);
        if (rval == -1)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_GET_CAPS_EX_VERSIONS failed errno=%d ",errno);
            retval=NOT_OK;
            break;
        }

        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Capabilities supported by audio decoder = 0x%x ",version);

      	if (version & AUDIO_DECODER_CAP_V3)
      	{
			AudioDecoderCapsV3 *audio_caps;
			gAudioDecoder[decoder].capsEx.capabilitySize = sizeof(AudioDecoderCapsV3);
			gAudioDecoder[decoder].capsEx.version = version;
			gAudioDecoder[decoder].capsEx.capability = MALLOC(sizeof(AudioDecoderCapsV3));
			if (gAudioDecoder[decoder].capsEx.capability == NULL)
			{
				AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory of size (%d) for storing the caps of audio decoder",sizeof(AudioDecoderCapsV3));
				retval=NOT_OK;
				break;
			}
            audio_caps = (AudioDecoderCapsV3 *)gAudioDecoder[decoder].capsEx.capability;

      	if((rval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_GET_CAPS_EX,&gAudioDecoder[decoder].capsEx))==-1)
      	{
      		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_GET_CAPS_EX_VERSIONS failed. errno=%d",errno );
      		retval=NOT_OK;
      		break;
      	}

      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio Decoder Features (Capabilities)....................");
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SupportedEncodingFormats = 0x%x",audio_caps->encodedFormats);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SupportedStreamFormats = 0x%x",audio_caps->streamFormats);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: Sources = 0x%x",audio_caps->sources);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: NumClockSyncConnections = 0x%x",audio_caps->numClockSyncConnections);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: Features = 0x%x",audio_caps->features);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SyncOffsetMax = 0x%x",audio_caps->syncOffsetMax);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SyncOffsetMin = 0x%x",audio_caps->syncOffsetMin);
      	gAudioDecoder[decoder].state = SHIM_DECODER_STOPPED;

		if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
		{
		    gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
		}
        else
        {
		    gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG;
		}

      	}

        else if(version & AUDIO_DECODER_CAP_V4)
      	{
			AudioDecoderCapsV4 *audio_caps;
			gAudioDecoder[decoder].capsEx.capabilitySize = sizeof(AudioDecoderCapsV4);
			gAudioDecoder[decoder].capsEx.version = version;
			gAudioDecoder[decoder].capsEx.capability = MALLOC(sizeof(AudioDecoderCapsV4));
			if (gAudioDecoder[decoder].capsEx.capability == NULL)
			{
				AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory of size (%d) for storing the caps of audio decoder",sizeof(AudioDecoderCapsV4));
				retval=NOT_OK;
				break;
			}
            audio_caps = (AudioDecoderCapsV4 *)gAudioDecoder[decoder].capsEx.capability;

      	if((rval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_GET_CAPS_EX,&gAudioDecoder[decoder].capsEx))==-1)
      	{
      		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_GET_CAPS_EX_VERSIONS failed. errno=%d",errno );
      		retval=NOT_OK;
      		break;
      	}

      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio Decoder Features (Capabilities)....................");
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SupportedEncodingFormats = 0x%x",audio_caps->encodedFormats);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SupportedStreamFormats = 0x%x",audio_caps->streamFormats);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: Sources = 0x%x",audio_caps->sources);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: NumClockSyncConnections = 0x%x",audio_caps->numClockSyncConnections);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: Features = 0x%x",audio_caps->features);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SyncOffsetMax = 0x%x",audio_caps->syncOffsetMax);
      	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SyncOffsetMin = 0x%x",audio_caps->syncOffsetMin);
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: encodedFormatsForPassthrough = 0x%x",audio_caps->encodedFormatsForPassthrough);
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: transcodeOutputFormats = 0x%x",audio_caps->transcodeOutputFormats);
      	gAudioDecoder[decoder].state = SHIM_DECODER_STOPPED;

		if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
		{
		    gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
		}
        else
        {
		    gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG;
        }

        SHIMGetTranscodeCapsEx(decoder,audio_caps->transcodeOutputFormats);

      	}

    else if(version & AUDIO_DECODER_CAP_V5)
    {
                    AudioDecoderCapsV5 *audio_caps;
                    gAudioDecoder[decoder].capsEx.capabilitySize = sizeof(AudioDecoderCapsV5);
                    gAudioDecoder[decoder].capsEx.version = version;
                    gAudioDecoder[decoder].capsEx.capability = MALLOC(sizeof(AudioDecoderCapsV5));
                    if (gAudioDecoder[decoder].capsEx.capability == NULL)
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory of size (%d) for storing the caps of audio decoder",sizeof(AudioDecoderCapsV4));
                        retval=NOT_OK;
                        break;
                    }
                    audio_caps = (AudioDecoderCapsV5 *)gAudioDecoder[decoder].capsEx.capability;
                if((rval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_GET_CAPS_EX,&gAudioDecoder[decoder].capsEx))==-1)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_GET_CAPS_EX_VERSIONS failed. errno=%d",errno );
                    retval=NOT_OK;
                    break;
                }
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio Decoder Features (Capabilities)....................");
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SupportedEncodingFormats = 0x%x",audio_caps->encodedFormats);
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SupportedStreamFormats = 0x%x",audio_caps->streamFormats);
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: Sources = 0x%x",audio_caps->sources);
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: NumClockSyncConnections = 0x%x",audio_caps->numClockSyncConnections);
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: Features = 0x%x",audio_caps->features);
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SyncOffsetMax = 0x%x",audio_caps->syncOffsetMax);
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: SyncOffsetMin = 0x%x",audio_caps->syncOffsetMin);
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: encodedFormatsForPassthrough = 0x%x",audio_caps->encodedFormatsForPassthrough);
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder: transcodeOutputFormats = 0x%x",audio_caps->transcodeOutputFormats);
                gAudioDecoder[decoder].state = SHIM_DECODER_STOPPED;
                if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
                {
                    gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
                }
                else
                {
                    gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG;
                }
                if(audio_caps->features &AUDIO_DECODER_FEATURE_INLINE_TRANSCODING)
                {
                    SHIMGetTranscodeCapsEx(decoder,audio_caps->transcodeOutputFormats);
                }
         }
        else
      	{
               AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Audio Decoder does not support V3/V4/V5 Capabilities");
      		retval=NOT_OK;
      		break;
      	}
	   }
	   else
	   {
	   		version = gAudioDecoder[decoder].capsEx.version;
            if( ( version & AUDIO_DECODER_CAP_V4 ) ||
                ( version & AUDIO_DECODER_CAP_V5 ) )
	   		{
				gAudioDecoder[decoder].state = SHIM_DECODER_STOPPED;
			}
	   }
    }while (0);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}


/******************************************************************************
 * Function:      SHIMGetTranscodeCapsEx
 * Inputs:        decoder - Identifies the decoder.
 *                    transcodeOutputFormats - All the transcode Output formats that are supported
 *                                                           by the audiodecoder device
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function opens the audio decoder device and retrieves its caps.
 ******************************************************************************/
HDI_STATUS SHIMGetTranscodeCapsEx(int decoder, uint32_t  transcodeOutputFormats)
{
  int retval = OK;
  int num_transcode_output_formats;
  uint32_t mask=0x00000001U;
  int i=0;
  int j=0;
  do
  	{
	  num_transcode_output_formats =  CountTranscodeOutputFormats(transcodeOutputFormats);
		/* Karthiks - This block can be optimized for speed given little extra memory */

	  if((num_transcode_output_formats != 0) && (num_transcode_output_formats <= MAX_TRANSCODE_FORMATS_SUPPORTED))
	  {
     	  gAudioDecoder[decoder].transcodecapsEx = MALLOC(num_transcode_output_formats * sizeof(AudioDecoderCodecTranscodeCaps));
     	  if (gAudioDecoder[decoder].transcodecapsEx == NULL)
     	  {
     		  AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_FATAL,"Could not allocate memory of size %d bytes for Audiodecoder device to hold trascode Capabilities",(num_transcode_output_formats * sizeof(AudioDecoderCodecTranscodeCaps)));
     		  retval=NOT_OK;
     		  break;
     	  }

          for(i=0; i < MAX_TRANSCODE_FORMATS_SUPPORTED && num_transcode_output_formats != 0 ; i++)
          {
              if( transcodeOutputFormats & mask)
              {
			  gAudioDecoder[decoder].transcodecapsEx[j].transcodeOutputFormat = mask;
        		  if((retval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_GET_TRANSCODE_CAPS,&gAudioDecoder[decoder].transcodecapsEx[j]))==-1)
        		  {
        			AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_GET_TRANSCODE_CAPS failed. errno=%d",errno );
        			retval=NOT_OK;
        			break;
        		  }
        			AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"IOCTL AUDIO_DECODER_GET_TRANSCODE_CAPS success. transcodeOutputFormat = %x, encodedformat = %x",gAudioDecoder[decoder].transcodecapsEx[i].transcodeOutputFormat, gAudioDecoder[decoder].transcodecapsEx[i].encodedFormats );
        		  num_transcode_output_formats-=1;
        		  j++;
              }
			  mask <<= 1;
		  }
	  	}
	    else
	    {
      	   AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," SHOULD NOT REACH HERE transcodeOutputFormats =%d", transcodeOutputFormats );
           retval = NOT_OK;
	    }
  	}while(0);

   return retval;
}


int CountTranscodeOutputFormats(uint32_t Formats)
{
   uint32_t mask=0x00000001U;
   int num_formats=0;
   AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Transcode Output Formats supported = 0x%x ", Formats);
   while (Formats)
   {
       if (Formats & mask)
           num_formats++;
       Formats >>= 1;
   }
   AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Number of Transcode Output Formats supported = %d ", num_formats);
   return num_formats;
}


/******************************************************************************
 * Function:      SHIMGetAudioDecoderName
 * Inputs:         decoder - Identifies the decoder.
 *                    name - buffer to hold the name of the decoder
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function returns the name of the decoder passed.
 ******************************************************************************/
HDI_STATUS SHIMGetAudioDecoderName(int decoder, char *name)
{
    if((gAudioDecoder[decoder].fd != -1) && gAudioDecoder[decoder].devName)
    {
        strcpy(name,gAudioDecoder[decoder].devName);
        return OK;
    }
    else
    {
        return NOT_OK;
    }
}

/******************************************************************************
 * Function:      SHIMConfigureAudioFormat
 * Inputs:        decoder - Identifies the decoder.
 *                    encodedFormat - Audio encoding format
 *                    streamFormat - Audio stream Format
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will configure the audio decoder with the necessary params.
 ******************************************************************************/
HDI_STATUS SHIMConfigureAudioFormat(DEVICE_NO decoder,uint32_t encodedFormat, uint32_t streamFormat)
{
    HDI_STATUS retval=OK;
    UBYTE err;
    int rval;

    /* BEGIN_IRIS_LIVE_SWESP */
    /* PURPOSE:  Audio decoder configured as memory source in swesp mode */
#if defined (SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined(IRIS_LIVE_SWESP)
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
    uint32_t source = 0;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK || defined(SHIM_ENABLE_DAI_SDK_SWESP) || IRIS_LIVE_SWESP */
    /* END_IRIS_LIVE_SWESP */

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d, encodedFormat = 0x%x, streamFormat = 0x%x",decoder,encodedFormat,streamFormat);

    OSSemPend(gAudioDecoder[decoder].sem,0,&err);
    if (err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
        return NOT_OK;
    }

    if (gAudioDecoder[decoder].state != SHIM_DECODER_RUNNING)
    {
		if( encodedFormat == AUDIO_DECODER_ENCODED_MPEG)
		{
            if(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V3)
            {
	            AudioDecoderCapsV3 *audio_caps;
                audio_caps = (AudioDecoderCapsV3 *)gAudioDecoder[decoder].capsEx.capability;
        		if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
        		{
        		    encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
        		}
            }

            else if (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
            {
        		AudioDecoderCapsV4 *audio_caps;
        		audio_caps = (AudioDecoderCapsV4 *)gAudioDecoder[decoder].capsEx.capability;
        		if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
        		{
        		     encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
        		}
            }

            else if(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)
            {
                AudioDecoderCapsV5 *audio_caps;
                audio_caps = (AudioDecoderCapsV5 *)gAudioDecoder[decoder].capsEx.capability;
                if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
                {
                    encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
                }
            }
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," encodedFormat = 0x%x ",encodedFormat);
		}

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
	  rval =  COREGetProducerDevInfo(
	   					gAudioDecoder[decoder].xconnection,
	   					&prod_dev_type,
	   					&prod_sub_type);

	     if (OK != rval )
	     {
		   AUDIODECODER_DBG(ALL_FEATURES,LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",gAudioDecoder[decoder].xconnection);
	     }

	       if (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS
		   || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_MSS_VOD
		   || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE )
	       {
               source = AUDIO_DECODER_INPUT_MEMORY;
	       }
		  else
		  {
#ifdef SHIM_ENABLE_DAI_SDK_SWESP
              if(XCIsLiveSubstitutionAvailable(gAudioDecoder[decoder].xconnection))
              {
                  AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_MILESTONE,"Audio decoder input source is Memory");
                  source =  AUDIO_DECODER_INPUT_MEMORY;
                  is_audio_configure_pending = FALSE;
              }
              else
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */
              {
                  source = AUDIO_DECODER_INPUT_DEMUX;
              }
          }
          AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," AUDIO_DECODER_INPUT source = 0x%x  ", source);
#else
#ifdef SHIM_ENABLE_DAI_SDK_SWESP
        if(XCIsLiveSubstitutionAvailable(gAudioDecoder[decoder].xconnection))
        {
            source =  AUDIO_DECODER_INPUT_MEMORY;
            is_audio_configure_pending = FALSE;
        }
        else
        {
            source = AUDIO_DECODER_INPUT_DEMUX;
        }
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_MILESTONE,"Audio decoder input source = 0x%x", source);

        /* BEGIN_IRIS_LIVE_SWESP */
        /* PURPOSE:  Audio decoder configured as memory source in swesp mode */
#elif defined (IRIS_LIVE_SWESP)
            source = AUDIO_DECODER_INPUT_DEMUX;
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */
        /* END_IRIS_LIVE_SWESP */
#endif/*SHIM_IP_HTTP_NONTS_PLAYBACK*/

        /* BEGIN_IRIS_LIVE_SWESP */
        /* PURPOSE:  Audio decoder configured as memory source in swesp mode */
#ifdef IRIS_LIVE_SWESP
        if(XCIsLiveSubstitutionAvailable(gAudioDecoder[decoder].xconnection))
        {
            source =  AUDIO_DECODER_INPUT_MEMORY;
        }
#endif /* IRIS_LIVE_SWESP */
        /* END_IRIS_LIVE_SWESP */


        /* Reconfigure the audio decoder if necessary */
        if ((encodedFormat != gAudioDecoder[decoder].config.encodedFormat) ||
            (streamFormat != gAudioDecoder[decoder].config.streamFormat)
#if defined (SHIM_IP_HTTP_NONTS_PLAYBACK)
            ||(source != gAudioDecoder[decoder].config.source)
            ||( (prod_sub_type != PRODUCER_DEV_SUB_TYPE_UNAVAILABLE) && (source != gAudioDecoder[decoder].configEx3.source) )
            /* BEGIN_IRIS_LIVE_SWESP */
            /* PURPOSE:  Audio decoder configured as memory source in swesp mode */
#elif defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined ( IRIS_LIVE_SWESP )
            ||(source != gAudioDecoder[decoder].config.source)
            ||(XCIsLiveSubstitutionAvailable(gAudioDecoder[decoder].xconnection))
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK  || defined(SHIM_ENABLE_DAI_SDK_SWESP) */
            /* END_IRIS_LIVE_SWESP */
            )
        {
            gAudioDecoder[decoder].config.encodedFormat = encodedFormat;
            gAudioDecoder[decoder].config.streamFormat = streamFormat;

            /* BEGIN_IRIS_LIVE_SWESP */
            /* PURPOSE:  Audio decoder configured as memory source in swesp mode */
#if defined (SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined (IRIS_LIVE_SWESP)
            gAudioDecoder[decoder].config.source = source;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK  || defined(SHIM_ENABLE_DAI_SDK_SWESP) || IRIS_LIVE_SWESP */
            /* END_IRIS_LIVE_SWESP */

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
            if(prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE)
            {
                if( (gAudioDecoder[decoder].capsEx.version & AUDIO_DECODER_CAP_V5 )&& \
                    (( AudioDecoderCapsV5 *)(gAudioDecoder[decoder].capsEx.capability))->features & AUDIO_DECODER_FEATURE_SECURE_PIPELINE )
                {
                    gAudioDecoder[decoder].configEx3.encodedFormat = gAudioDecoder[decoder].config.encodedFormat;
                    gAudioDecoder[decoder].configEx3.streamId = gAudioDecoder[decoder].config.streamId;
                    gAudioDecoder[decoder].bIsSecure = true;
                    gAudioDecoder[decoder].configEx3.source = AUDIO_DECODER_INPUT_MEMORY;
                    gAudioDecoder[decoder].configEx3.streamFormat = STREAM_FORMAT_MPEG_ES;
                    gAudioDecoder[decoder].configEx3.pipelineMode=AUDIO_DECODER_PIPELINE_MODE_SECURE;
                    gAudioDecoder[decoder].configEx3.destMemoryRegion=AUDIO_DECODER_APPLICATION_USE_SECURE;
                }
            }
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
            retval=SHIMConfigureAudioDecoder(decoder);
            if (retval != OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ConfigureAudioDecoder returned failure for decoder %d",(int)decoder);
                retval=NOT_OK;
            }
        }
        else
        {

                if ((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
                   ||( (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)&&((( AudioDecoderCapsV5 *)(gAudioDecoder[decoder].capsEx.capability))->features &AUDIO_DECODER_FEATURE_INLINE_TRANSCODING))
                )
           {
               if((rval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_TRANSCODE_CONFIGURE,&gAudioDecoder[decoder].curr_transcode_output_format))==-1)
               {
               	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_TRANSCODE_CONFIGURE failed. errno=%d",errno );
               	retval=NOT_OK;
               }
           }

        }

    }

   OSSemPost(gAudioDecoder[decoder].sem);
   AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
   return retval;
}

/******************************************************************************
 * Function:      SHIMConfigureAudioDecoder
 * Inputs:        decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will configure the audio decoder with the necessary params.
 ******************************************************************************/
HDI_STATUS SHIMConfigureAudioDecoder(int decoder)
{
    HDI_STATUS retval=OK;
    int count;

    int16_t digital_attenuation_offset=0,mixer_attenuation_offset=0,dolby_tb11_attenuation=0;
#ifdef SPDIF_SUPPORTED
    int temp_index;
#endif
    int rval;
    int num_transcode_output_formats = 0;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d",decoder);

    do
    {
		if((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V3))
		{
			AudioDecoderCapsV3 *audio_caps;

/*
            In some STBS with AC3 support only for pass-through (i.e no decoding support for AC3),
            drivers are not reporting the AC3 support in their capabilities. As per the CDI specification,
            the ioctl AUDIO_DECODER_CONFIGURE_EX2 shall not be given unsupported audio formats for configuration.
            In-order to support these STBs SHIM needs to override the CDI specification and go ahead with the
            audio decoder configuration for pass-through. Feature diversity (SHIM_CONFIG_SKIP_AC3_CAPS_VALIDATION)
            is needed to allow this for AC3 pass-through.
            This driver behavior shall not be seen with the issue 15 drivers or later as the specification
            clearly specifies the list of formats supported for decoding and pass-through respectively.

            This feature diversity shall be removed once the respective projects move to latest drivers.
            As of now this issue is seen only on ASTRO
 */
            audio_caps = (AudioDecoderCapsV3 *)gAudioDecoder[decoder].capsEx.capability;
            if((!(audio_caps->encodedFormats & gAudioDecoder[decoder].config.encodedFormat))
#ifdef SHIM_CONFIG_SKIP_AC3_CAPS_VALIDATION
            &&((gAudioDecoder[decoder].config.encodedFormat & (AUDIO_DECODER_ENCODED_AC3_PLUS | AUDIO_DECODER_ENCODED_AC3)) == 0)
#endif
            )
            {
               AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Encoded format is not supported by the driver , driver supports : %#x  user option %#x",audio_caps->encodedFormats,gAudioDecoder[decoder].config.encodedFormat);
               retval = NOT_OK;
               break;
            }
		}

		else if (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
		{
			AudioDecoderCapsV4 *audio_caps;
            audio_caps = (AudioDecoderCapsV4 *)gAudioDecoder[decoder].capsEx.capability;
            if(!(audio_caps->encodedFormatsForPassthrough &  gAudioDecoder[decoder].config.encodedFormat)  &&
            !(audio_caps->encodedFormats &  gAudioDecoder[decoder].config.encodedFormat))
            {
               AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Encoded format is not supported by the driver, \
                                Supported Enc Format : %#x Supported Passthru Format :%#x    \
                                Required encoder format : %#x",audio_caps->encodedFormats,
                                audio_caps->encodedFormatsForPassthrough,gAudioDecoder[decoder].config.encodedFormat);
               retval = NOT_OK;
               break;
            }

		}

            else if (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)
                {
                    AudioDecoderCapsV5 *audio_caps;
                    audio_caps = (AudioDecoderCapsV5 *)gAudioDecoder[decoder].capsEx.capability;
                    if(!(audio_caps->encodedFormatsForPassthrough &  gAudioDecoder[decoder].config.encodedFormat)  &&
                    !(audio_caps->encodedFormats &  gAudioDecoder[decoder].config.encodedFormat))
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Encoded format is not supported by the driver, \
                        Supported Enc Format : %#x Supported Passthru Format :%#x    \
                        Required encoder format : %#x",audio_caps->encodedFormats,
                        audio_caps->encodedFormatsForPassthrough,gAudioDecoder[decoder].config.encodedFormat);
                        retval = NOT_OK;
                        break;
                    }
                }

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
            retval = NOT_OK;
            break;
        }

        else
        {

                 if ((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
                    ||( (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)&&((( AudioDecoderCapsV5 *)(gAudioDecoder[decoder].capsEx.capability))->features &AUDIO_DECODER_FEATURE_INLINE_TRANSCODING))
                    )
        {
            if(gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG_ISO ||
                    gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG_LAYER3 ||
                    gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_MPEG )
            {

                   gAudioDecoder[decoder].curr_transcode_output_format = 0;

            }
            else if(gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_AC3  ||
                    gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_AC3_PLUS)
            {
                  if(!((((AudioDecoderCapsV4 *)(gAudioDecoder[decoder].capsEx.capability))->transcodeOutputFormats) &  AUDIO_DECODER_TRANSCODE_OUTPUT_AC3))
                  {
                      AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_WARNING," AC3 Transcoding is not supported ");
                      gAudioDecoder[decoder].curr_transcode_output_format = 0 ;
                  }
                  else
                  {
			 uint32_t  transcodeOutputFormats = 0;
			 if (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
			 {
			 	transcodeOutputFormats = (AudioDecoderCapsV4 *)gAudioDecoder[decoder].capsEx.capability;
			 }
			 else if (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)
			 {
			 	transcodeOutputFormats = (AudioDecoderCapsV5 *)gAudioDecoder[decoder].capsEx.capability;
			 }
			 num_transcode_output_formats =  CountTranscodeOutputFormats(transcodeOutputFormats);

			 for(count=0; count < num_transcode_output_formats; count++)
                      {
                          if(gAudioDecoder[decoder].transcodecapsEx[count].transcodeOutputFormat == AUDIO_DECODER_TRANSCODE_OUTPUT_AC3)
                          {
                              SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got the encoded formats for the trancode output ");
                              if(AUDIO_DECODER_ENCODED_AC3_PLUS & gAudioDecoder[decoder].transcodecapsEx[count].encodedFormats)
                              {
                                  SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"  Supports AC3 PLUS --> AC3 transcoding ");
                              }
                              else
                              {
                                  SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_WARNING," AC3 PLUS --> AC3 transcoding is NOT Supported.  ");
                              }
                              break;
                          }
                      }
                      gAudioDecoder[decoder].curr_transcode_output_format = AUDIO_DECODER_TRANSCODE_OUTPUT_AC3 ;
                  }
            }
            else
            {
                   gAudioDecoder[decoder].curr_transcode_output_format = 0;
                   /* REVISIT: Need to Handle the trancoding of AAC and other formats if required in future */
            }
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," Transcode output format = %d", gAudioDecoder[decoder].curr_transcode_output_format);
            /* REVISIT - Should the trancode caps be checked here ? */
            if((rval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_TRANSCODE_CONFIGURE,&gAudioDecoder[decoder].curr_transcode_output_format))==-1)
            {
            	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_TRANSCODE_CONFIGURE failed. errno=%d",errno );
            	retval=NOT_OK;
            	break;
            }
        }

        }

#if 0
	dolby_tb11_attenuation = DOLBY_TB11_RECOMMENDATION_DEFAULT_VALUE_IN_DB;

      	dolby_tb11_attenuation=SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB;
#endif
#ifdef SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING

		if(gAudioDecoder[decoder].mode!=AUDIO_DECODER_COMPRESSION_RF_MODE)
		{
			   gAudioDecoder[decoder].mode=AUDIO_DECODER_COMPRESSION_RF_MODE;
	                rval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_SET_COMPRESSION_MODE,(void *)gAudioDecoder[decoder].mode);
	                if(rval !=0)
	                {
	                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"****ConfigureAudioDecoder: AUDIO_DECODER_SET_COMPRESSION_MODE ioctl failed, errno = %d\n", errno);
	                    retval=NOT_OK;
	                    break;
	                }
		}
#endif
        digital_attenuation_offset=mixer_attenuation_offset=0;
#ifndef SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING
	if(dolby_tb11_attenuation!=0)
	{
		switch( gAudioDecoder[decoder].mode)
		{
			case AUDIO_DECODER_COMPRESSION_RF_MODE:
			if(gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG ||
				gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG_LAYER3 ||
				gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_AC3  ||
				gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_AC3_PLUS ||
				gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_MPEG_ISO )
				{
					digital_attenuation_offset= -(dolby_tb11_attenuation*DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR);   /*offset of -11db or 8db*/
					AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
					"digital_attenuation_offset value is %d \n dolby_tb11_attenuation value is %d",digital_attenuation_offset,dolby_tb11_attenuation);
				}
			break;

			case AUDIO_DECODER_COMPRESSION_LINE_MODE:
			if(gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG ||
				gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG_LAYER3 ||
				gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_MPEG_ISO )
				{
					mixer_attenuation_offset= -(dolby_tb11_attenuation*DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR);   /*offset of -11db or 8db*/
					AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
					"mixer_attenuation_offset value is %d \ndolby_tb11_attenuation value is %d",mixer_attenuation_offset,dolby_tb11_attenuation);
				}
			break;

			default:
			AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"incorrect compression mode ");
		}
#ifdef SPDIF_SUPPORTED
		for(temp_index =0; temp_index < SHIM_CONFIG_NUM_SPDIF_DEVICES; temp_index++)
		{
			retval= SHIMsetSpdifDefaultAttenuationOffset( temp_index, digital_attenuation_offset);
			if(retval != OK)
			{
				AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMsetSpdifDefaultAttenuationOffset temp_index= %d failed retval %d",temp_index,retval);
				break;
			}
		}
#endif

#ifdef AUDIO_MIXER_SUPPORTED
		retval= SHIMsetAudioMixerattenuationOffset(decoder,0,mixer_attenuation_offset);
		if(retval != OK)
		{
			AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMsetAudioMixerattenuationOffset failed retval %d",retval);
		}

#endif
	}
#else
	 AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING is enabled");
/*
	 	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ADDING ATTENUATION ON HDMI OUTPUT");
		output_index=SHIM_GetSPDIFIndexbyOutput(HDMI_OUTPUT);
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"INITIAL USER_SET_MODE is %d \n AND HDMI OURPUT INDEX is %d",gSPDIFDevice[output_index].user_set_mode,output_index);
		retval=HDISHIM_SetDigitalAudioOutputPreference(decoder,HDMI_OUTPUT,gSPDIFDevice[output_index].user_set_mode);
		if(retval != OK)
		{
		    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI_SetAttenuationValueInDB_ByUserSettingMode failed retval %d",retval);
		}

#ifdef SPDIF_SUPPORTED
    	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ADDING ATTENUATION ON SPDIF");
    	output_index=SHIM_GetSPDIFIndexbyOutput(IEC958_OUTPUT);
    	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"INITIAL USER_SET_MODE is %d \n AND SPDIF OURPUT INDEX is %d",gSPDIFDevice[output_index].user_set_mode,output_index);
    	retval=HDISHIM_SetDigitalAudioOutputPreference(decoder,IEC958_OUTPUT,gSPDIFDevice[output_index].user_set_mode);
    	if(retval != OK)
   	 {
       	 AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI_SetAttenuationValueInDB_ByUserSettingMode failed retval %d",retval);
    	}
#endif
*/
#endif /*SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING*/
    }while (0);


    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}
/* This API is introduced specifically for Netflix/Youtube/Hotstar - User Content based usecases where we
 * need to update the Audio codec encoding format in the decoder and where only one id exists in the stream.
 * An ideal use case would be for Audio Codec change in Frame injection usecases
 */
HDI_STATUS HDISHIM_SetEncodingType(DEVICE_NO decoder,ULONG encodingFormat)
{
    HDI_STATUS status = OK;
    HDI_STATUS result = OK;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CURRENT source = %d streamFormat = %d encodedFormat = %d streamId = %d \n",gAudioDecoder[decoder].config.source,gAudioDecoder[decoder].config.streamFormat,gAudioDecoder[decoder].config.encodedFormat,gAudioDecoder[decoder].config.streamId);
    gAudioDecoder[decoder].config.source = AUDIO_DECODER_INPUT_MEMORY;
    gAudioDecoder[decoder].config.streamFormat = STREAM_FORMAT_MPEG_PES;
    gAudioDecoder[decoder].config.encodedFormat = encodingFormat;
    gAudioDecoder[decoder].config.streamId = AUDIO_DECODER_IGNORE_ID;

    result=SHIMConfigureAudioDecoder(decoder);
    if (result !=OK)
    {
         AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"\nConfigureAudioDecoder returned failure for decoder %d",(int)decoder);
         result=NOT_OK;
    }
    return status;

}
/*
HDMI (for a DD Compliant TV)/ SPDFI Output
User selected mode will be DIGITAL_AUDIO_USER_PREF_AC3 or DIGITAL_AUDIO_USER_PREF_AC3_PLUS

 _______________________________________________________________________________
|	Input Audio Codec		Decoded to stereo PCM?	LUFS at step 20	  Volume Control	|
|	Mpeg1L2						Yes 					-31				Yes			|
|	AAC/HE AAC					Yes					-31				Yes		|
|	DD							No					-31				NO			|
|	DD+							No					-31				NO			|
|_______________________________________________________________________________|

HDMI output for DD non- compliant TV
User selected mode will be  DIGITAL_AUDIO_USER_PREF_PCM or  DIGITAL_AUDIO_USER_PREF_AC3 or DIGITAL_AUDIO_USER_PREF_AC3_PLUS.
 ________________________________________________________________________________
|	Input Audio Codec		Decoded to stereo PCM?	 LUFS at step 20	Volume Control	|
|	Mpeg1L2						Yes					-23				Yes			|
|	AAC/HE AAC					Yes					-23				Yes			|
|	DD							Yes					-23				Yes			|
|	DD+							Yes					-23				Yes			|
|_______________________________________________________________________________|


At Audio mixer level mixer attenuation offset -3dB is applied. So that any -23dB is applied at the mixer level.
MPEG STREAM
1: In case of PCM output chosen by the user then the attenuation level being -23dB is applied to the mixer.
2: In case of DD/DD+ output chosen by the user then additional attenuation offset of -8dB is applied at the SPDIF Formatter to make to total to -31dB.
DD/DD+ STREAM
1: In case of PCM output chosen by the user then the output would be through Audio Decoder and  Audio mixer therefore mixer attenuation offset of -23dB is applied to the mixer.
2: In case of DD/DD+ output chosen by the user it will be a pass through.
*/

HDI_STATUS HDISHIM_SetDigitalAudioOutputPreference(DEVICE_NO decoder,DIGITAL_AUDIO_OUTPUT output_device ,DIGITAL_AUDIO_USER_PREFERNCE output_preference)
{
	HDI_STATUS retval=OK;
#ifdef SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING
    int16_t digital_attenuation_offset=0,mixer_attenuation_offset=0, analogue_attenution=0;
    int16_t dolby_decoder_version =0;
    int digital_index;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder  :%d",decoder);

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"logical decoder id passed (%d). isPrimary[%d]",
                            (int)decoder, gSHIMDecoderContext[decoder].decoderContext.isPrimary);
        return PARAMETER_ERROR;
    }

    decoder = gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

    if (!IS_VALID_AUDO_DECODER(decoder))
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"isPrimary[%d] decoder[%d]",
                            gSHIMDecoderContext[decoder].decoderContext.isPrimary, decoder);
        return PARAMETER_ERROR;
    }

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"DIGITAL_AUDIO_OUTPUT is %d , DIGITAL_AUDIO_USER_PREFERNCE is %d ",decoder,output_device,output_preference);

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
    /* DMT4 platforms doesn't support AC3 decoding. In stereo(DECODED_PCM) user preference,
     * configure the AC3 codec and start the audio decoder causing abnormal states in audio driver.
     * This will lead the macro blocks in video and no audio further channel changes. If set the
     * DD PASS_THROUGH user preference, AV is good in all the channel changes. So always configure
     * the DD PASS_THROUGH for AC3 codec only for AC3 decoding not supported platforms.
     */
    if ((gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_AC3) &&
       (output_preference == DIGITAL_AUDIO_USER_PREF_PCM)&&
       (FALSE == SHIM_SwtspIsDolbyAudioDecodingSupported()))
    {
        output_preference = DIGITAL_AUDIO_USER_PREF_AC3;
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_MILESTONE,"Forcing USER_PREF_PCM to USER_PREF_AC3");
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */


    /* BEGIN_IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH */
    /* PURPOSE: Forced AC3 audio in Pass through mode, configuring in PCM mode causes audio loss on next channel */
#ifdef IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH
    if ((gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_AC3) &&
       (output_preference == DIGITAL_AUDIO_USER_PREF_PCM))
    {
        output_preference = DIGITAL_AUDIO_USER_PREF_AC3;
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_MILESTONE,"Forcing USER_PREF_PCM to USER_PREF_AC3");
    }
#endif /* IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH */
    /* END_IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH */

    if(gAudioDecoder[decoder].capsEx.version<AUDIO_DECODER_CAP_V5)
    {
        dolby_decoder_version = AUDIO_DECODER_DOLBY_DECODER_VERSION_MS10_OR_EARLIER;
    }
    else
    {
        AudioDecoderCapsV5 * audioCaps =  (AudioDecoderCapsV5 *) gAudioDecoder[decoder].capsEx.capability;
        dolby_decoder_version = audioCaps->dolbyDecoderVersion;
    }
    if(dolby_decoder_version==AUDIO_DECODER_DOLBY_DECODER_VERSION_MS10_OR_EARLIER)
    {
    digital_index = SHIM_GetSPDIFIndexbyOutput(output_device);/*where output is HDMI or spdif*/

    gSPDIFDevice[digital_index].user_set_mode = output_preference;

    if( (output_preference ==  DIGITAL_AUDIO_USER_PREF_PCM)||(output_preference==DIGITAL_AUDIO_USER_PREF_AC3_PLUS)||(output_preference==DIGITAL_AUDIO_USER_PREF_AC3))
    {
        gSPDIFDevice[digital_index].attenuation=0;
        gSPDIFDevice[digital_index].attenuation_offset=0;
#ifdef AUDIO_OUT_PUT_SUPPORTED
            gAudioOutput.attenuation_offset =0;

#endif
    }
    else
     {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USER SET MODE IS STEREO MODE LINE NO %d");
     }
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"COMPRESSION MODE BEING %x \nUSER SETTING MODE IS %d",gAudioDecoder[decoder].mode,gSPDIFDevice[digital_index].user_set_mode);
    if(gAudioDecoder[decoder].mode ==AUDIO_DECODER_COMPRESSION_RF_MODE)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_DECODER_COMPRESSION_RF_MODE");

        if( gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_AC3  ||
                gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_AC3_PLUS)
        {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"setting attenuation value in audio mixer**********");
		if(SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB!=11) /*if the value is 8*/
		{
			mixer_attenuation_offset= -(3*DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR);
		}
		else
		{
			AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB is %d",SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB);
		}
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"mixer attenuation offset is %d",mixer_attenuation_offset);
        }

        if(gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG ||
                    gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG_LAYER3 ||
                    gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_MPEG_ISO||
                    gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG2_AAC||
                    gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG4_AAC)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"the output device index is %d",digital_index);
            if(((output_device == IEC958_OUTPUT)||(output_device==HDMI_OUTPUT)) && ((gSPDIFDevice[digital_index].user_set_mode==DIGITAL_AUDIO_USER_PREF_AC3)||(gSPDIFDevice[digital_index].user_set_mode==DIGITAL_AUDIO_USER_PREF_AC3_PLUS)))
            {

                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"setting attenuation value in spdif formatter for SPDIF output**********");
                digital_attenuation_offset= -(SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB*DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR);
            }
            else
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"********PCM MODE**********");
            }
        }

         retval=SHIMsetAudioMixerattenuationOffset(PRIMARY_AUDIO_MIXER_ID,0,mixer_attenuation_offset);/*avoid the call 2 times*/
        if(retval != OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMsetAudioMixerattenuationOffset failed retval %d",retval);
        }

		if(output_preference!=DIGITAL_AUDIO_USER_PREF_PCM)
		{
#ifdef SHIM_CONFIG_VOLUME_CONTROL_OFF
	        retval=SHIMsetSpdifDefaultAttenuationOffset(digital_index, digital_attenuation_offset);
	        if(retval != OK)
	        {
	            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMsetSpdifDefaultAttenuationOffset failed retval %d",retval);
	        }
#else
	     	gSPDIFDevice[digital_index].attenuation_offset = digital_attenuation_offset;
#endif
		}
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ENCODED FORMAT %x**********",gAudioDecoder[decoder].config.encodedFormat);

       digital_attenuation_offset=0;
       mixer_attenuation_offset=0;
    }
    else if(gAudioDecoder[decoder].mode ==AUDIO_DECODER_COMPRESSION_LINE_MODE)
    {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_DECODER_COMPRESSION_LINE_MODE");
            if((gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG) ||
                    (gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG_LAYER3) ||
                    (gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_MPEG_ISO ))
            {
                 mixer_attenuation_offset= -(11*DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR);   /*offset of -11db or 8db*/
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_DECODER_COMPRESSION_LINE_MODE mixer_attenuation_offset value is %d ",mixer_attenuation_offset);
            }
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"UNKNOWN MODE");
    }

    if((output_preference==DIGITAL_AUDIO_USER_PREF_PCM)
#ifndef SHIM_CONFIG_VOLUME_CONTROL_OFF
        ||(gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG ||
                    gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG_LAYER3 ||
                    gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_MPEG_ISO )
#endif
	)
    {
        retval=SHIMSetDigitalAudioLevels(gSPDIFDevice[digital_index].last_set_volume,gSPDIFDevice[digital_index].last_set_volume);
        if(retval!=OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMSetDigitalAudioLevels failed retval %d",retval);
        }
    }

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"****************************************************************");
    }
    else if(dolby_decoder_version ==AUDIO_DECODER_DOLBY_DECODER_VERSION_MS11)
    {
        digital_index = SHIM_GetSPDIFIndexbyOutput(output_device);/*where output is HDMI or spdif*/
        gSPDIFDevice[digital_index].user_set_mode = output_preference;
        if( (output_preference ==  DIGITAL_AUDIO_USER_PREF_PCM)||(output_preference==DIGITAL_AUDIO_USER_PREF_AC3_PLUS)||(output_preference==DIGITAL_AUDIO_USER_PREF_AC3))
        {
            gSPDIFDevice[digital_index].attenuation=0;
            gSPDIFDevice[digital_index].attenuation_offset=0;
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"USER SET MODE IS STEREO MODE LINE NO %d");
        }
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"COMPRESSION MODE BEING %x \nUSER SETTING MODE IS %d",gAudioDecoder[decoder].mode,gSPDIFDevice[digital_index].user_set_mode);
        if(gAudioDecoder[decoder].mode ==AUDIO_DECODER_COMPRESSION_RF_MODE)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_DECODER_COMPRESSION_RF_MODE");
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"setting attenuation value in audio mixer**********");
                if(SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB!=11) /*if the value is 8*/
                {
                    analogue_attenution= -(3*DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR);
                }
                else
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB is %d",SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB);
                }
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"mixer attenuation offset is %d",mixer_attenuation_offset);
            }
            if(output_preference==DIGITAL_AUDIO_USER_PREF_PCM)
            {
                /*
                    dolby attenuation will be 0 or -3 for PCM selection from the USER as the mixer output is -20dB based on bharti or other projects
                */
                if(SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB!=11)
                    digital_attenuation_offset = -(3*DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR);
                else
                    digital_attenuation_offset =0;
            }
            if(gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG ||
            gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG_LAYER3 ||
            gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_MPEG_ISO||
            gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG2_AAC||
            gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG4_AAC)
            {
                mixer_attenuation_offset =- (SHIM_CONFIG_DOLBY_TB11_RECOMMENDATION_IN_DB *DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR);
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"the output device index is %d",digital_index);
                if(((output_device == IEC958_OUTPUT)||(output_device==HDMI_OUTPUT)) && ((gSPDIFDevice[digital_index].user_set_mode==DIGITAL_AUDIO_USER_PREF_AC3)||(gSPDIFDevice[digital_index].user_set_mode==DIGITAL_AUDIO_USER_PREF_AC3_PLUS)))
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"setting attenuation value in spdif formatter for SPDIF output**********");
                        /*
                            Configuration is for all the boxes
                            For user selection DOLBY and stream MPEG attenuation should be -31dB
                        */
                           digital_attenuation_offset= -(11*DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR);
                }
                else
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"********PCM MODE**********");
                }
            }
            /*To set the mixer attenuation for the first time for MPEG decoder output*/
            retval=SHIMsetAudioMixerattenuationOffset(PRIMARY_AUDIO_MIXER_ID,0,mixer_attenuation_offset);/*avoid the call 2 times*/
            if(retval != OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMsetAudioMixerattenuationOffset failed retval %d",retval);
            }
#ifdef AUDIO_OUT_PUT_SUPPORTED
            gAudioOutput.attenuation_offset = analogue_attenution;
#endif
            if(output_preference!=DIGITAL_AUDIO_USER_PREF_PCM)
            {
#ifdef SHIM_CONFIG_VOLUME_CONTROL_OFF
                retval=SHIMsetSpdifDefaultAttenuationOffset(digital_index, digital_attenuation_offset);
                if(retval != OK)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMsetSpdifDefaultAttenuationOffset failed retval %d",retval);
                }
#else
                gSPDIFDevice[digital_index].attenuation_offset = digital_attenuation_offset;
#endif
            }
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ENCODED FORMAT %x**********",gAudioDecoder[decoder].config.encodedFormat);
        }
        else if(gAudioDecoder[decoder].mode ==AUDIO_DECODER_COMPRESSION_LINE_MODE)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_DECODER_COMPRESSION_LINE_MODE");
            if((gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG) ||
            (gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG_LAYER3) ||
            (gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_MPEG_ISO ))
            {
                 analogue_attenution= -(11*DOLBY_TB11_RECOMMENDATION_MULTIPLYING_FACTOR);   /*offset of -11db */
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_DECODER_COMPRESSION_LINE_MODE mixer_attenuation_offset value is %d ",mixer_attenuation_offset);
            }
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"UNKNOWN MODE");
        }
        if((output_preference==DIGITAL_AUDIO_USER_PREF_PCM)
#ifndef SHIM_CONFIG_VOLUME_CONTROL_OFF
        ||(gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG ||
        gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_MPEG_LAYER3 ||
        gAudioDecoder[decoder].config.encodedFormat ==  AUDIO_DECODER_ENCODED_MPEG_ISO )
#endif
        )
        {
            retval=SHIMSetDigitalAudioLevels(gSPDIFDevice[digital_index].last_set_volume,gSPDIFDevice[digital_index].last_set_volume);
            if(retval!=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMSetDigitalAudioLevels failed retval %d",retval);
            }
        }
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"****************************************************************");
    }

#endif
return retval;
}


/******************************************************************************
 * Function:      SHIMStartAudioDecoder
 * Inputs:        decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/NO_PID
 * Description:  This function will start the audio decoder device.
 ******************************************************************************/
HDI_STATUS SHIMStartAudioDecoder(int decoder)
{
    int  rval;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
        "Calling IOCTL AUDIO_DECODER_START_EX for decoder id %d",decoder);

    /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
    /* PURPOSE: Incase of decoder baseline selected, starting of decoder is controlled by iris client  */
#if defined ( SHIM_ENABLE_DAI_SDK_SWTSP ) || defined(IRIS_LIVE_SWTSP)
    if ((FALSE == SHIM_SWTSP_IsBaselineSwitchEnabled()) ||
       (FALSE == XCIsLiveSubstitutionAvailable(gAudioDecoder[decoder].xconnection)))
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || IRIS_LIVE_SWTSP */
    /* END_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
    {
        /* Start the Audio Decoder */
        rval = AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_START_EX, NULL);
        if(rval != 0)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_START_EX returned failure. errno = %d", errno);
            return NOT_OK;
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            "IOCTL AUDIO_DECODER_START_EX for decoder id %d PASSED",decoder);

            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_MILESTONE,
                             "@@PMON@@,mark,hw,start-audio-decoder,%u,a-decoder-id=,%d",
                             gAudioDecoder[decoder].xconnection,decoder);
        }
    }

    return OK;
}

/******************************************************************************
 * Function:      SHIMStopAudioDecoder
 * Inputs:        decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/NO_PID
 * Description:  This function will stop the audio decoder device and flush the rate buffer.
 ******************************************************************************/
HDI_STATUS SHIMStopAudioDecoder(int decoder)
{
    int  rval;
    AudioDecoderRateBufferState rate;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Calling IOCTL AUDIO_DECODER_STOP for decoder id %d",decoder);

    /* Stop the Audio Decoder Device */
    rval = AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_STOP, NULL);
    if (rval != 0)
    {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_STOP returned failure. errno = %d", errno);
            return NOT_OK;
    }

    /* Flush the audio rate buffer */
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Calling IOCTL AUDIO_DECODER_FLUSH_RATE_BUFFER for decoder id %d",decoder);
    rval = AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_FLUSH_RATE_BUFFER, NULL);
    if (rval != 0)
    {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_FLUSH_RATE_BUFFER returned failure. errno = %d", errno);
            return NOT_OK;
    }

#ifndef FEATURE_DAI_SDK
    rval = AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_GET_RATE_BUFFER_STATE,  &rate);
    if (rval != 0)
    {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_GET_RATE_BUFFER_STATE returned failure. errno = %d", errno);
            return NOT_OK;
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," ---- Stopped the audio decoder and flushed the rate buffer ---- Rate buffer level now  = %d/%d", rate.currentLevel, rate.size);

    }
#endif

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_MILESTONE,
                         "@@PMON@@,mark,hw,stop-audio-decoder,%u,a-decoder-id=,%d",
                         gAudioDecoder[decoder].xconnection,decoder);


    return OK;
}


/******************************************************************************
 * Function:      SHIMAttachAudioDecoderToClocksync
 * Inputs:        decoder - Identifies the decoder.
 *                    clocksync - Clocksync identifier
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will attach the audio decoder with clock sync device.
 ******************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS SHIMAttachAudioDecoderToClocksync(int decoder,intptr_t clocksync)
#else
HDI_STATUS SHIMAttachAudioDecoderToClocksync(int decoder,int clocksync)

#endif
{
    HDI_STATUS retval=OK;
    int rv;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"audio Decoder:%d, ClockSync : %d",decoder,clocksync);

    rv=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_ATTACH_CLOCK_SYNC,(void *)clocksync);
    if (rv == -1)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_ATTACH_CLOCK_SYNC returned failure. errno =%d",errno);
        retval=NOT_OK;
    }

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      SHIMGetAudioDecoderState
 * Inputs:        decoder - Identifies the decoder.
 *                    audioDecState - Pointer to store the audio decoder state.
 * Ouputs:        audioDecState
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will return the current state of audio decoder.
 ******************************************************************************/
HDI_STATUS SHIMGetAudioDecoderState(DEVICE_NO decoder, AUDIO_STATE *audioDecState)
{
    UBYTE err;

    if(!IS_VALID_AUDO_DECODER(decoder))
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid decoder id(%d) passed. Max decoders present = %d",decoder,MAX_NO_AUDIO_DECODER);
        return NOT_OK;
    }

    OSSemPend(gAudioDecoder[decoder].sem,0,&err);
    if (err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
        return NOT_OK;
    }

    switch (gAudioDecoder[decoder].state)
    {
        case SHIM_DECODER_CLOSED:
        case SHIM_DECODER_OPENED:
        case SHIM_DECODER_CONFIGURED:
        case SHIM_DECODER_ATTACHED:
        case SHIM_DECODER_STOPPED:
            *audioDecState = AUDIO_STOPPED;
            break;
        case SHIM_DECODER_RUNNING:
            *audioDecState = AUDIO_RUNNING;
            break;
        default:
            *audioDecState = AUDIO_ERROR;
            break;
    }

    OSSemPost(gAudioDecoder[decoder].sem);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Returning audio decoder state as %d",*audioDecState );
    return OK;
}


HDI_STATUS SHIMSaveAudioESfilterConfig(DEVICE_NO decoder,
                                        int es_filter_fd,
                                        DemuxElementaryfilter demux_elementry_filter)
{
    UBYTE os_err;
    HDI_STATUS status =OK;
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"decoder = %d",decoder);

    OSSemPend(gAudioDecoder[decoder].sem,0,&os_err);

    if(os_err == OS_NO_ERR)
    {
        /*keep the audio es filter config */
        gAudioDecoder[decoder].audio_esfilter_fd=es_filter_fd;
        gAudioDecoder[decoder].audio_esfilter_config.filterMode=demux_elementry_filter.filterMode;
        gAudioDecoder[decoder].audio_esfilter_config.streamType=demux_elementry_filter.streamType;
        gAudioDecoder[decoder].audio_esfilter_config.outputDevice.length=demux_elementry_filter.outputDevice.length;
        memcpy(gAudioDecoder[decoder].audio_esfilter_config.outputDevice.name,demux_elementry_filter.outputDevice.name,demux_elementry_filter.outputDevice.length);

        OSSemPost(gAudioDecoder[decoder].sem);
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend failed for audio_decoder[0].sem returned = %d",os_err);
        status=NOT_OK;
    }

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d",status);
    return status;
}


/******************************************************************************
 * Function:      HDIStartAudioXt
 * Inputs:        decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/NO_PID
 * Description:  This function will start/enable the audio decoding process.
 ******************************************************************************/
HDI_STATUS HDIStartAudioXt(DEVICE_NO decoder)
{
    HDI_STATUS          result = OK;
    UBYTE err;
    int log_dec;
#ifdef SHIM_TRANSCODING_FEATURE
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
#endif /* SHIM_TRANSCODING_FEATURE */


    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder :%d",decoder);

	if (!IS_VALID_LOGICAL_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"logical decoder id passed (%d). isPrimary[%d]",
         							(int)decoder, gSHIMDecoderContext[decoder].decoderContext.isPrimary);
		return PARAMETER_ERROR;
	}

    log_dec = decoder;
    decoder	= gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

	if (!IS_VALID_AUDO_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"isPrimary[%d] decoder[%d]",
         							gSHIMDecoderContext[decoder].decoderContext.isPrimary, decoder);
		return PARAMETER_ERROR;
	}

    OSSemPend(gAudioDecoder[decoder].sem,0,&err);
    if (err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
        return NOT_OK;
    }
    gAudioDecoder[decoder].core_started_decoder=TRUE;

    /* Release the semaphore */
    OSSemPost(gAudioDecoder[decoder].sem);

    result = SHIMStartAudioXt(decoder);
    if(result != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_StartAudioXt failed");
    }
#ifdef SHIM_TRANSCODING_FEATURE
    else
    {
      int transcoder;
      ENCODER_STATES encStates;

       result = COREResolveXconnectionXt(gSHIMDecoderContext[log_dec].xconn,
               &x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);

       if(result != OK)
       {
           VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %d", result);
           return NOT_OK;
       }

      if ((x_cons_type ==  CDT_DECODER_TO_DRM_TO_NETWORK)
	  	   || (x_cons_type ==  CDT_DECODER_TO_DRM_TO_FILE))
      {
         transcoder = SHIM_GetTranscoderNumber(gSHIMDecoderContext[log_dec].xconn);

         encStates  = ENCODER_ENCODING;
         SHIM_UpdateTrancoderStatus(transcoder, AUDIO_ENCODER , encStates, -1);
      }
    }
#endif /* SHIM_TRANSCODING_FEATURE */

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

HDI_STATUS SHIMStartAudioXt(DEVICE_NO decoder)
{
    HDI_STATUS          result = OK;
    int                 rval;
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    HDI_PL_AUDIO_STATUS_CHANGED_XT audioStatusPl;
    OS_STATUS           osStatus;
    UBYTE err;
    MS_ITEM_STATE item_state = MS_ITEM_STATE_INVALID;
    XCONNECTION         xConnection;
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
    BOOLEAN SkipPidCheck = FALSE;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
#ifdef IP_FRONTEND_SUPPORTED
    unsigned long IP_FE_mode=0;
#endif /* IP_FRONTEND_SUPPORTED */
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    bool bIsUsbCamPlay;
#endif

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"audio Decoder :%d",decoder);


#if 0
    result = SHIMGetDecoderXConnection(decoder,&xConnection);
    if (result != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMGetDecoderXConnection returned failure %d", result);
        return NOT_OK;
    }
#else
	xConnection = gAudioDecoder[decoder].xconnection;
#endif/*#if 0*/

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
    if(XCIsLiveSubstitutionAvailable(xConnection))
    {
        /* Start the demux associated to the audio decoder before decoder configure for swesp*/
        result = Demux_StartStopAudioElementryFilter(xConnection,TRUE);
        if (result != OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Demux_StartStopAudioElementryFilter returned failure. rval = %d ",rval);
            return NOT_OK;
        }

        if(XCIsLiveSubstitutionAvailable(gAudioDecoder[decoder].xconnection))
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
                    return NOT_OK;
                }
            }
        }
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */

    /* BEGIN_IRIS_LIVE_SWESP_FIX */
    /* PURPOSE: For No Audio issue after stop and start during Card removable/signal loss and recovery case */
#ifdef IRIS_LIVE_SWESP_FIX
    SHIM_Iris_NotifyAudioDecoderStart(xConnection, decoder);
#endif /* IRIS_LIVE_SWESP_FIX */
    /* END_IRIS_LIVE_SWESP_FIX */

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xConnection :%d",xConnection);

    result = COREResolveXconnectionXt(xConnection,
                    &x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);

    if(result != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %u", result);
        return NOT_OK;
    }
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    bIsUsbCamPlay = SHIM_IsUsbCamPlayback(xConnection);
    if (bIsUsbCamPlay == TRUE)
    {
        result = CoreResolveDemuxUsbCam(xConnection, &x_demux_dev_no);
        if(result != OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CoreResolveDemuxUsbCam returned %u", result);
            return NOT_OK;
        }
    }
#endif

    do
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            "XConn = %d, Demux no = %d, Prod type = %d, Prod num = %d, Cons type = %d, Cons num = %d",
            xConnection,x_demux_dev_no,x_prod_type,x_prod_dev_no,x_cons_type,x_cons_dev_no);

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    result =  COREGetProducerDevInfo(xConnection,
                                                            &prod_dev_type,
                                                            &prod_sub_type);

    if (OK != result )
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",xConnection);
     }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) )*/

        /* Check if the audio pids are set by calling HDISetConsumerPidsXt */
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
         if ((prod_dev_type == PDT_MEMORYFRONTEND )
		 	&& ((prod_sub_type == PRODUCER_DEV_SUB_TYPE_NONTS)
		 	|| (prod_sub_type == PRODUCER_DEV_SUB_TYPE_NONTS_SECURE)
	 		|| (prod_sub_type == PRODUCER_DEV_SUB_TYPE_MSS_VOD)))
         {
            SkipPidCheck = TRUE;
         }
#endif /* (IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED) */
        if ( FALSE == SkipPidCheck )
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
        {
            if (IsPidSet(x_demux_dev_no,AUDIO_DECODER) != TRUE)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Pids not set for the XConnection. %d",xConnection);
                return NO_PID;
            }
        }

        OSSemPend(gAudioDecoder[decoder].sem,0,&err);
        if (err!=OS_NO_ERR)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
            return NOT_OK;
        }

         /* Start the decoder only if it is not already running */
        if(gAudioDecoder[decoder].state == SHIM_DECODER_RUNNING)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio decoder is already in the running state.");
          err = (UBYTE)OSSemPost(gAudioDecoder[decoder].sem);

          if (err!=OS_NO_ERR)
          {
              AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to release the semaphore for decoder %d",(int)decoder);
              return NOT_OK;
          }
            break;
        }

       /* Release the semaphore */
       err = (UBYTE)OSSemPost(gAudioDecoder[decoder].sem);

       if (err!=OS_NO_ERR)
       {
           AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to release the semaphore for decoder %d",(int)decoder);
           return NOT_OK;
        }

#ifdef IP_FRONTEND_SUPPORTED
        /* If the front end is IP then get the configured mode. */
        if (x_prod_type == PDT_IPFRONTEND )
        {
            if(getIPFEConfiguredMode(x_prod_dev_no,&IP_FE_mode) != OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"getIPFEConfiguredMode function call failed for xconnection %d",xConnection);
                result = NOT_OK;
                break;
            }
        }
#endif /* IP_FRONTEND_SUPPORTED */

        if ((x_prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
		  	|| ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET))
#endif /* (IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED) */
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
#if defined(METRO_IP_TUNING) || defined(IP_VOD_SUPPORTED)
             ||( ( x_prod_type==PDT_IPFRONTEND)
             && (IP_FE_mode & IP_FRONT_END_MODE_BUFFERED) )
#endif
           )
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_AUDIO TRUE ",xConnection);
            result = HDI2MSItemControlComponent(xConnection, SHIM_HDI2MS_AUDIO, TRUE);
            if (result != OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemControlComponent returned failure. result = %d",result);
                result=NOT_OK;
                break;
            }
            /* Get the current state of the xconnection, If it is not in running state then perform running of it */
            result = HDI2MSGetItemState(xConnection, &item_state);
            if( (result == OK) && (item_state != MS_ITEM_RUNNING)
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
		  	&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
		  	&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
		  	&& prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD
#endif /* (IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED) */
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
			)
            {
                /* Call runitem for this xconnection */
                result = HDI2MSRunItem(xConnection);
                /* If RunItem fails then call stop item and perform closeitem. of this xconnnection. */
                if (result != OK)
                {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSRunItem returned failure. result = %d",result);

                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_AUDIO FALSE ",xConnection);
                        result = HDI2MSItemControlComponent(xConnection, SHIM_HDI2MS_AUDIO, FALSE);
                        if (result != OK)
                        {
                            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemControlComponent returned failure. result = %d",result);
                        }

                        result = NOT_OK;
                        break;
                }
            }
        }
        else
        {
            result = SHIMStartAudioDecoder(decoder);
            if (result != OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMStartAudioDecoder returned failure.");
                result = NOT_OK;
                break;
            }

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
            if(!XCIsLiveSubstitutionAvailable(gAudioDecoder[decoder].xconnection))
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */
            {
                rval = Demux_StartStopAudioElementryFilter(xConnection,TRUE);
                if (rval != OK)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Demux_StartStopAudioElementryFilter returned failure. rval = %d ",rval);
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Stopping the audio decoder as demux start failed. ");
                    SHIMStopAudioDecoder(decoder);
                    result = NOT_OK;
                    break;
                }
            }
        }

#ifdef FEATURE_HWESP
        result = SHIM_ESProcessor_SelectSource (xConnection,SHIM_ESPROCESSOR_PES_TYPE_AUDIO);
        if (result != OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_ESProcessor_SelectSource for Audio returned failure.");
            result = NOT_OK;
            break;
        }
#endif /* FEATURE_HWESP */

        OSSemPend(gAudioDecoder[decoder].sem,0,&err);
        if (err!=OS_NO_ERR)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
            return NOT_OK;
        }
        /* Currently core is not interested in the changed parameters, it is just interested in the status */
        gAudioDecoder[decoder].state = SHIM_DECODER_RUNNING;

        SHIMGetAudioProperties(gAudioDecoder[decoder].config.encodedFormat,&audioStatusPl.audio_state);
        audioStatusPl.xconnection = xConnection;
        audioStatusPl.audio_state.state = AUDIO_RUNNING;
        audioStatusPl.change_mask = (AUDIO_STATE_CHANGED | AUDIO_CODING_CHANGED | AUDIO_DECODING_CHANGED);

        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting HDI_EV_AUDIO_STATUS_CHANGED_XT to Core, result = %d",
            result);
       /* Release the semaphore */
       err = (UBYTE)OSSemPost(gAudioDecoder[decoder].sem);

       if (err!=OS_NO_ERR)
       {
           AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to release the semaphore for decoder %d",(int)decoder);
           return NOT_OK;
       }
        osStatus = OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT,&audioStatusPl, sizeof(audioStatusPl));
        if(osStatus != OS_NO_ERR)
        {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned failure. retval = %d",osStatus);
                result = NOT_OK;
                break;
        }
    }while (0);



    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      HDISetAudioRouting
 * Inputs:         routing_mode - The routing mode to be configured on the audio decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR/FEATURE_NOT_SUPPORTED/HARDWARE_RESTRICTION
 * Description:  This function will enable the CORE to control the routing of audio.
 ******************************************************************************/
HDI_STATUS HDISetAudioRouting(AUDIO_ROUTING routing_mode)
{
    HDI_STATUS retval=OK;
   #ifdef ENABLE_LP64_SUPPORT
	intptr_t rv, channel;
   #else
    int rv,channel;
   #endif
    UBYTE err;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"routing mode = %d", routing_mode);

    OSSemPend(gAudioDecoder[DEC_0].sem,0,&err);
    if(err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",DEC_0);
        return NOT_OK;
    }

    switch(routing_mode)
    {
    case AUDIO_NORMAL:
        channel=AUDIO_DECODER_CHANNEL_DEFAULT;
        break;

    case AUDIO_MONO:
        channel=AUDIO_DECODER_CHANNEL_MONO_MIX;
        break;

    case AUDIO_LEFT:
        channel=AUDIO_DECODER_CHANNEL_MONO_LEFT;
        break;

    case AUDIO_RIGHT:
        channel=AUDIO_DECODER_CHANNEL_MONO_RIGHT;
        break;

    default:
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameter as argument %d ",routing_mode);
        retval= PARAMETER_ERROR;
        break;
    }

    if(retval==OK)
    {
        /* SGMAUDIO: Revisit this condition. This can be changed to != AUDIO_ERROR */
        if ((gAudioDecoder[DEC_0].state == SHIM_DECODER_RUNNING) || (gAudioDecoder[DEC_0].state == SHIM_DECODER_STOPPED))
        {
            rv=AUDIODECODER_IOCTL(gAudioDecoder[DEC_0].fd,AUDIO_DECODER_SELECT_CHANNEL,(void *)channel);
            if (rv!=0)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_SELECT_CHANNEL returned failure. errno = %d",errno);
                    retval=NOT_OK;
            }
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Audio decoder is not in correct state");
            retval=NOT_OK;
        }
    }

    OSSemPost(gAudioDecoder[DEC_0].sem);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      HDIStopAudioXt
 * Inputs:         decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will enable the CORE to stop the MPEG audio decoding process.
 ******************************************************************************/
HDI_STATUS HDIStopAudioXt(DEVICE_NO decoder)
{
    HDI_STATUS result = OK;
    UBYTE err;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder  :%d",decoder);

	if (!IS_VALID_LOGICAL_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"logical decoder id passed (%d). isPrimary[%d]",
         							(int)decoder, gSHIMDecoderContext[decoder].decoderContext.isPrimary);
		return PARAMETER_ERROR;
	}

    decoder	= gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

	if (!IS_VALID_AUDO_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid decoder[%d]", decoder);
		return PARAMETER_ERROR;
	}

    OSSemPend(gAudioDecoder[decoder].sem,0,&err);
    if(err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
        return NOT_OK;
    }

    gAudioDecoder[decoder].core_started_decoder=FALSE;

    /* Release the semaphore */
    OSSemPost(gAudioDecoder[decoder].sem);

    result = SHIMStopAudioXt(decoder);
    if(result != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_StopAudioXt failed");
    }

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

HDI_STATUS SHIMStopAudioXt(DEVICE_NO decoder)
{
    HDI_STATUS result = OK;
    int rval;
    HDI_PL_AUDIO_STATUS_CHANGED_XT audioStatusPl;
    OS_STATUS osStatus;
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    UBYTE err;
#ifdef IP_FRONTEND_SUPPORTED
    unsigned long IP_FE_mode=0;
#endif /* IP_FRONTEND_SUPPORTED */
    XCONNECTION xConnection;
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d",decoder);
#if 0
    result = SHIMGetDecoderXConnection(decoder,&xConnection);
    if (result != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMGetDecoderXConnection returned failure %d", result);
        return NOT_OK;
    }
#else
	xConnection = gAudioDecoder[decoder].xconnection;
#endif

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
    if(XCIsLiveSubstitutionAvailable(gAudioDecoder[decoder].xconnection))
    {
        is_audio_configure_pending = TRUE;
    }
#endif/* SHIM_ENABLE_DAI_SDK_SWESP */

    /* BEGIN_IRIS_LIVE_SWESP_FIX */
    /* PURPOSE: For No Audio issue after stop and start during Card removable/signal loss and recovery case */
#ifdef IRIS_LIVE_SWESP_FIX
    SHIM_Iris_NotifyAudioDecoderStop(gAudioDecoder[decoder].xconnection);
#endif/* IRIS_LIVE_SWESP_FIX */
    /* END_IRIS_LIVE_SWESP_FIX */


    if( (gAudioDecoder[decoder].capsEx.version & AUDIO_DECODER_CAP_V5 )&& \
        ((( AudioDecoderCapsV5 *)(gAudioDecoder[decoder].capsEx.capability))->features & AUDIO_DECODER_FEATURE_SECURE_PIPELINE ))
    {
        gAudioDecoder[decoder].bIsSecure = false;
    }

    result = COREResolveXconnectionXt(xConnection,  &x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if(result != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned error. retval = %d", result);
        return NOT_OK;
    }

    do
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,
            "XConn = %d, Demux no = %d, Prod type = %d, Prod num = %d, Cons type = %d, Cons num = %d",
            xConnection,x_demux_dev_no,x_prod_type,x_prod_dev_no,x_cons_type,x_cons_dev_no);

        OSSemPend(gAudioDecoder[decoder].sem,0,&err);
        if(err!=OS_NO_ERR)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
            return NOT_OK;
        }

        if (gAudioDecoder[decoder].state != SHIM_DECODER_RUNNING)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder is already in the stopped condition");
            break;
        }

#ifdef IP_FRONTEND_SUPPORTED
        if( x_prod_type==PDT_IPFRONTEND )
        {
            /* If the front end is IP then get the configured mode. */
            if(getIPFEConfiguredMode(x_prod_dev_no,&IP_FE_mode) != OK)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"getIPFEConfiguredMode function call failed for xconnection %d",xConnection);
            }
        }
#endif
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
	  result =  COREGetProducerDevInfo(
	   					xConnection,
	   					&prod_dev_type,
	   					&prod_sub_type);

	     if (OK != result )
	     {
		   AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",xConnection);
	        break;
	     }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) )*/


        if((x_prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
		  	|| ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
			||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET))
#endif /* (IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED) */
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
#if defined(METRO_IP_TUNING) || defined(IP_VOD_SUPPORTED)
                        ||( (x_prod_type == PDT_IPFRONTEND) &&
                                (IP_FE_mode & IP_FRONT_END_MODE_BUFFERED) )
#endif
          )
        {
             /* Release the semaphore */
             OSSemPost(gAudioDecoder[decoder].sem);

           AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_AUDIO FALSE ",xConnection);
            result = HDI2MSItemControlComponent(xConnection, SHIM_HDI2MS_AUDIO, FALSE);

           OSSemPend(gAudioDecoder[decoder].sem,0,&err);
           if(err!=OS_NO_ERR)
           {
               AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
               return NOT_OK;
           }

            if (result != OK)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemControlComponent returned failure. result = %d", result);
                    result = NOT_OK;
                    break;
            }

        }
        else
        {
            rval=Demux_StartStopAudioElementryFilter(xConnection,FALSE);
            if (rval != OK)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Demux_StartStopAudioElementryFilter returned failure");
                    result = NOT_OK;
                    break;
            }
#ifdef FEATURE_HWESP
            result=SHIM_ESProcessor_ResetSource (xConnection,SHIM_ESPROCESSOR_PES_TYPE_AUDIO,TRUE);
            if (result != OK)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_ESProcessor_ResetSource for Audio returned failure");
                    result = NOT_OK;
                    break;
            }
#endif /* FEATURE_HWESP */

            result = SHIMStopAudioDecoder(decoder);
            if (result !=OK)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMStopAudioDecoder returned failure for decoder %d",(int)decoder);
                    result = NOT_OK;
                    break;
            }
        }

        gAudioDecoder[decoder].state = SHIM_DECODER_STOPPED;
#ifdef NO_CODE
        /* CORE is calling HDIStopSoundFileXt now (called after HDIStopAudioXt call). So, the workaround in shim is removed*/
        /* Sometimes after making a call to HDIPlaySoundFileXt, CORE is not making a call to HDIStopSoundFileXt and
           instead making a call to HDIStopAudioXt. Hence we are changing the audio decoder configuation to INPUT_DEMUX here */
        if(gAudioDecoder[decoder].config.source != AUDIO_DECODER_INPUT_DEMUX)
        {
            gAudioDecoder[decoder].config.source=AUDIO_DECODER_INPUT_DEMUX;

            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Changing the AudioDecoder configuration from INPUT_MEMORY to INPUT_DEMUX");
            result=SHIMConfigureAudioDecoder(decoder);
            if (result !=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ConfigureAudioDecoder returned failure for decoder %d",(int)decoder);
                result=NOT_OK;
            }
        }
#endif
        /* Post an event to Core to say that audio status has changed */
        audioStatusPl.xconnection = xConnection;
        audioStatusPl.change_mask = AUDIO_STATE_CHANGED;
        audioStatusPl.audio_state.state= AUDIO_STOPPED;
        SHIMGetAudioProperties(gAudioDecoder[decoder].config.encodedFormat,&audioStatusPl.audio_state);

        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting HDI_EV_AUDIO_STATUS_CHANGED_XT event to Core");
        osStatus = OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT,&audioStatusPl, sizeof(audioStatusPl));
        if(osStatus != OS_NO_ERR)
        {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned failure. retval = %d",osStatus);
                result = NOT_OK;
                break;
        }
    }while (0);

    /* Release the semaphore */
    OSSemPost(gAudioDecoder[decoder].sem);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      playBackStopAudioDecoderXt
 * Inputs:         xcon - XConnection.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function is added to stop the audio decoder in case of Playback when EOF is reached.
 *                     This function is introduced because ES-Filter will be closed if HDIStopAudioXt is called,
 *                     to avoid this the new function is added where ES-Filter will not be closed and if there is a
 *                     call for playback again it will happen..
 ******************************************************************************/
HDI_STATUS playBackStopAudioDecoderXt(XCONNECTION xcon)
{
    HDI_STATUS result = OK;
    HDI_PL_AUDIO_STATUS_CHANGED_XT audioStatusPl;
    OS_STATUS osStatus;
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    UBYTE err;
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"XConnection  :%d",xcon);

    result = COREResolveXconnectionXt(xcon,&x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if(result != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %d", result);
        return NOT_OK;
    }

#if 0
	if ( (MAX_NUM_AV_DECODERS > 1)
        && gSHIMDecoderContext[x_cons_dev_no].decoderContext.isPrimary == FALSE)
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"isPrimary[%d] logical decoder[%d]",
         								gSHIMDecoderContext[x_cons_dev_no].decoderContext.isPrimary, x_cons_dev_no);
		return PARAMETER_ERROR;
	}
#endif

	if (!IS_VALID_LOGICAL_DECODER(x_cons_dev_no))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"logical decoder id passed (%d). isPrimary[%d]",
         								(int)x_cons_dev_no, gSHIMDecoderContext[x_cons_dev_no].decoderContext.isPrimary);
		return PARAMETER_ERROR;
	}

    x_cons_dev_no	= gSHIMDecoderContext[x_cons_dev_no].decoderContext.AudioDecoderNr;

	if (!IS_VALID_AUDO_DECODER(x_cons_dev_no))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"isPrimary[%d] decoder[%d]",
         							gSHIMDecoderContext[x_cons_dev_no].decoderContext.isPrimary, x_cons_dev_no);
		return PARAMETER_ERROR;
	}
    do
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"XConn = %d, Demux no = %d, Prod type = %d, Prod num = %d, Cons type = %d, Cons num = %d",
            xcon,x_demux_dev_no,x_prod_type,x_prod_dev_no,x_cons_type,x_cons_dev_no);

        OSSemPend(gAudioDecoder[x_cons_dev_no].sem,0,&err);
        if(err!=OS_NO_ERR)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)x_cons_dev_no);
            return NOT_OK;
        }

        if (SHIM_DECODER_RUNNING != gAudioDecoder[x_cons_dev_no].state)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"Audio Decoder is already in the stopped state");
            result = OK;
            break;
        }

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
	  result =  COREGetProducerDevInfo(
	   					xcon,
	   					&prod_dev_type,
	   					&prod_sub_type);

	     if (OK != result )
	     {
		   AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",xcon);
	        break;
	     }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK))*/
        /* If the producer type is of FILE then only notify the mediastreamer to stop the decoder. */
        if((x_prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
		  	|| ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
		 )
        {

          /* Release the semaphore */
             OSSemPost(gAudioDecoder[x_cons_dev_no].sem);

            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_AUDIO FALSE ",xcon);
            if((result = HDI2MSItemControlComponent(xcon, SHIM_HDI2MS_AUDIO, FALSE)) != OK)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemControlComponent returned failure. result = %d", result);
            }

           OSSemPend(gAudioDecoder[x_cons_dev_no].sem,0,&err);
           if(err!=OS_NO_ERR)
           {
               AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)x_cons_dev_no);
               return NOT_OK;
           }

        }

        /* Post an event to Core to say the audio status has changed */
        gAudioDecoder[x_cons_dev_no].state = SHIM_DECODER_STOPPED;
        audioStatusPl.xconnection = xcon;
        audioStatusPl.audio_state.state = AUDIO_STOPPED;
        audioStatusPl.change_mask = AUDIO_STATE_CHANGED;

        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posting HDI_EV_AUDIO_STATUS_CHANGED_XT event to Core");

        SHIMGetAudioProperties(gAudioDecoder[x_cons_dev_no].config.encodedFormat,&audioStatusPl.audio_state);

        osStatus = OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT,&audioStatusPl, sizeof(audioStatusPl));
        if (osStatus != OS_NO_ERR)
        {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned failure. retval = %d",osStatus);
                result = NOT_OK;
                break;
        }
    }while (0);

    /* Release the semaphore */
    OSSemPost(gAudioDecoder[x_cons_dev_no].sem);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      HDIGetAudioStatusXt
 * Inputs:         decoder - Identifies the decoder.
 *                    a_status_p - Structure into which the audio decoder status has to be stored
 * Ouputs:        a_status_p
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR
 * Description:  This function will enable the CORE to obtain the current status of audio decoder.
 ******************************************************************************/
HDI_STATUS HDIGetAudioStatusXt(DEVICE_NO decoder, AUDIO_STATUS *a_status_p)
{
    HDI_STATUS result = OK;
    AUDIO_STATUS audio_state;
    UBYTE err;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder  :%d",decoder);

	if (!IS_VALID_LOGICAL_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"logical decoder id passed (%d). isPrimary[%d]",
         														(int)decoder, gSHIMDecoderContext[decoder].decoderContext.isPrimary);
		return PARAMETER_ERROR;
	}

    decoder	= gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

	if (!IS_VALID_AUDO_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"isPrimary[%d] decoder[%d]",
         							gSHIMDecoderContext[decoder].decoderContext.isPrimary, decoder);
		return PARAMETER_ERROR;
	}

    if (a_status_p == NULL)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error");
        return PARAMETER_ERROR;
    }

    OSSemPend(gAudioDecoder[decoder].sem,0,&err);
    if(err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
        result=NOT_OK;
    }
    else
    {
        /*update the audio status in initdata structure*/
        SHIMGetAudioProperties(gAudioDecoder[decoder].config.encodedFormat,&audio_state);

        switch (gAudioDecoder[decoder].state)
        {
        case SHIM_DECODER_CLOSED:
        case SHIM_DECODER_OPENED:
        case SHIM_DECODER_CONFIGURED:
        case SHIM_DECODER_ATTACHED:
        case SHIM_DECODER_STOPPED:
            audio_state.state = AUDIO_STOPPED;
            break;
        case SHIM_DECODER_RUNNING:
            audio_state.state = AUDIO_RUNNING;
            break;
        default:
            audio_state.state = AUDIO_ERROR;
            break;
        }

        memcpy(a_status_p, &audio_state, sizeof(AUDIO_STATUS));
        OSSemPost(gAudioDecoder[decoder].sem);
    }

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

HDI_STATUS SHIMWriteAudiodata(int audio_fd,UBYTE *audio_sample,ULONG number_of_bytes)
{
        int num = 0;

        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d, Audio_type : %d, NoOfbytes :%d, EventQualifier : %d",audio_fd,audio_sample,number_of_bytes);

        while (TRUE)
        {
            num=write(audio_fd, audio_sample, number_of_bytes);
            if (num == -1)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not write the audio file to the audio decoder. errno =%d",errno);
                    return NOT_OK;
            }

            number_of_bytes -= num;
            if (number_of_bytes==0)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Audio Data Write number_of_bytes = ",number_of_bytes );
                break;
            }
            audio_sample +=num;
        }

        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Retruning OK ");
        return OK;
}

/******************************************************************************
 * Function:      HDIPlaySoundFileInLoop
 * Inputs:         decoder - Identifies the decoder.
 *                    audio_type : Identifies the format of the audio sample data
 *                    audio_sample : pointer to the start of audio sound file
 *                    number_of_bytes : total number of bytes contained within the audio sound file
 *                    event_qualifier : event qualifier to identify this play request
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR/NO_XCONNECTION
 * Description:  This function starts playing an audio sound file using a particular decoder
 ******************************************************************************/
HDI_STATUS HDIPlaySoundFileInLoop (DEVICE_NO decoder,
                                          AUDIO_TYPE audio_type,
                                          UBYTE *audio_sample,
                                          ULONG number_of_bytes,
                                          ULONG event_qualifier,
                                          ULONG loop_count)
{
    int rval;
    UBYTE err;
    int audio_fd=-1;
    HDI_STATUS result = OK;
    AudioDecoderConfigurationEx2 audio_config;  /* Local (temporary) variable, used to store the stream details (audio info) */
    XCONNECTION xConnection;
    size_t low_threshold_level;
    int temp_events;
	uint32_t audio_transcode_output_format = 0;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder:%d, Audio_type : %d, NoOfbytes :%d, EventQualifier : %d",decoder,audio_type,number_of_bytes,event_qualifier);

	if (!IS_VALID_LOGICAL_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"logical decoder id passed (%d). isPrimary[%d]",
         														(int)decoder, gSHIMDecoderContext[decoder].decoderContext.isPrimary);
		return PARAMETER_ERROR;
	}

    decoder	= gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

	if (!IS_VALID_AUDO_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"isPrimary[%d] decoder[%d]",
         							gSHIMDecoderContext[decoder].decoderContext.isPrimary, decoder);
		return PARAMETER_ERROR;
	}

#if 0
    result = SHIMGetDecoderXConnection(decoder,&xConnection);
    if (result != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMGetDecoderXConnection returned failure %d", result);
        return NOT_OK;
    }
#else
	xConnection = gAudioDecoder[decoder].xconnection;
#endif

    if (((audio_type != MPEG1_PES) && (audio_type != MPEG2_PES)) || (audio_sample == NULL))
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameter");
        return PARAMETER_ERROR;
    }

    if (number_of_bytes == 0)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameter. number_of_bytes passed is zero");
        return PARAMETER_ERROR;
    }

    OSSemPend(gAudioDecoder[decoder].sem,0,&err);
    if (err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
        return NOT_OK;
    }

    do
    {
	if(((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V3) && (!((((AudioDecoderCapsV3 *)(gAudioDecoder[decoder].capsEx.capability))->sources) &  AUDIO_DECODER_INPUT_MEMORY)))
        ||
	   ((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4) && (!((((AudioDecoderCapsV4 *)(gAudioDecoder[decoder].capsEx.capability))->sources) &  AUDIO_DECODER_INPUT_MEMORY)))

       ||( (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)&&(!((((AudioDecoderCapsV5 *)(gAudioDecoder[decoder].capsEx.capability))->sources) &  AUDIO_DECODER_INPUT_MEMORY)))
)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Audio Decoder does not support playing from memory");
            result = NOT_OK;
            break;
        }

        if((gAudioDecoder[decoder].core_started_decoder) && (xConnection != XCONNECTION_INVALID))
        {
            result=Demux_StartStopAudioElementryFilter(xConnection,FALSE);
            if(result!=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Demux_StartStopAudioElementryFilter Failed");
                break;
            }
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," CORE has not started the decoder or No valid xconection present, xconn = %d ",xConnection );
        }

        /* Check if the audio decoder is connected to DEMUX or MEMORY. If AudioDecoder is not connected to MEMORY,
           reconfigure the audio decoder to INPUT_MEMORY */
        if (gAudioDecoder[decoder].config.source != AUDIO_DECODER_INPUT_MEMORY)
        {
            /* If the audio decoder is connected to demux and is in running state, stop the decoder */
            if(gAudioDecoder[decoder].state == SHIM_DECODER_RUNNING)
            {
                    result = SHIMStopAudioDecoder(decoder);
                    if (result !=OK)
            {
                            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMStopAudioDecoder returned failure for decoder %d",(int)decoder);
                            result = NOT_OK;
                            break;
           }

                    /* Change the state of audio decoder to stopped */
                    gAudioDecoder[decoder].state = SHIM_DECODER_STOPPED;
            }


            /* Temporarily storing the Audio Decoder info (stream details) for restoring */
            audio_config.streamFormat = gAudioDecoder[decoder].config.streamFormat;
            audio_config.encodedFormat = gAudioDecoder[decoder].config.encodedFormat;
            audio_config.streamId = gAudioDecoder[decoder].config.streamId;
			audio_transcode_output_format = gAudioDecoder[decoder].curr_transcode_output_format;

            /* Reconfigure the audio decoder to INPUT_MEMORY */
            gAudioDecoder[decoder].config.streamFormat= STREAM_FORMAT_MPEG_ES;
	    gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG;

            if(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V3)
            {
		AudioDecoderCapsV3 *audio_caps;
                audio_caps = (AudioDecoderCapsV3 *)gAudioDecoder[decoder].capsEx.capability;
		if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
		{
		  gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
		}
            }

            else if (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
            {
				AudioDecoderCapsV4 *audio_caps;
				audio_caps = (AudioDecoderCapsV4 *)gAudioDecoder[decoder].capsEx.capability;
				if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
				{
					gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
				}
            }

                    else if(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)
                    {
                        AudioDecoderCapsV5 *audio_caps;
                        audio_caps = (AudioDecoderCapsV5 *)gAudioDecoder[decoder].capsEx.capability;
                        if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
                        {
                            gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
                        }
                        }
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," encodedFormat = 0x%x ",gAudioDecoder[decoder].config.encodedFormat);
            gAudioDecoder[decoder].config.streamId=AUDIO_DECODER_IGNORE_ID;
            gAudioDecoder[decoder].config.source=AUDIO_DECODER_INPUT_MEMORY;

            result=SHIMConfigureAudioDecoder(decoder);
            if (result !=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ConfigureAudioDecoder returned failure for decoder %d",(int)decoder);
                result=NOT_OK;
                break;
            }

                            if ((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
                               ||( (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)&&((( AudioDecoderCapsV5 *)(gAudioDecoder[decoder].capsEx.capability))->features &AUDIO_DECODER_FEATURE_INLINE_TRANSCODING))
            )
            {
                int i;
                uint32_t transcode_output = 0;
                for( i = 0 ; i < SHIM_CONFIG_NUM_SPDIF_DEVICES && gSPDIFDevice[i].source == DECODED_PCM ; i++)
                {
                   /*Checking if all the spdif outputs are set to DECODED_PCM */
                }

                if(i == SHIM_CONFIG_NUM_SPDIF_DEVICES)
                {
                    if((rval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_TRANSCODE_CONFIGURE,&transcode_output))==-1)
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,LOG_ERROR,"IOCTL AUDIO_DECODER_TRANSCODE_CONFIGURE failed. errno=%d",errno );
                        result=NOT_OK;
                        break;
                    }
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Transcode is configured to NULL since transcoding is not required ");
                }
                else
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Transcoding is required and it is already configured ");
                }
            }


            /* Updating the Audio Decoder info (stream details) for restoring */
            /* Source is not updated here, since it will be restored when CORE calls HDIStopSoundFileXt */
		    gAudioDecoder[decoder].config.streamFormat = audio_config.streamFormat;
		    gAudioDecoder[decoder].config.encodedFormat = audio_config.encodedFormat;
		    gAudioDecoder[decoder].config.streamId=audio_config.streamId;
			gAudioDecoder[decoder].curr_transcode_output_format=audio_transcode_output_format;
        }

        if (gAudioDecoder[decoder].state != SHIM_DECODER_RUNNING)
        {
            result = SHIMStartAudioDecoder(decoder);
            if (result != OK)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMStartAudioDecoder returned failure.");
                    result = NOT_OK;
                    break;
            }

            /* Change the audio decoder state to RUNNING */
            gAudioDecoder[decoder].state = SHIM_DECODER_RUNNING;
        }

        gAudioDecoder[decoder].bPlayingFromMemory = TRUE;
        gAudioDecoder[decoder].eventQualifierOfClipInMemory = event_qualifier;

        temp_events = AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY ;

        f_audio_clip_bytes = number_of_bytes;
        f_audio_sample = audio_sample;
        temp_audio_sample = audio_sample;
        audio_bytes_written = 0;
        f_loop_count_of_audio_clip = loop_count;

        /* Get the actual fd of the audio decoder from the CDI_PROXY module */
        iCDIP_GetFD(gAudioDecoder[decoder].fd, &audio_fd);

         result = SHIMWriteAudiodata(audio_fd, audio_sample, number_of_bytes);
         if (result == NOT_OK)
         {
                 AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not write the audio file to the audio decoder. errno =%d",errno);
                 OSSemPost(gAudioDecoder[decoder].sem);
                 return NOT_OK;
         }

         /*loop_count 0 -> Infinite loop, i.e till HDIStopSoundFileXt is called */
        if((loop_count ==0) || ( loop_count > 1 ))
        {
                     AudioDecoderRateBufferState rate;
/* Set the low threshold */
/* int ioctl(int fd,
             int request == AUDIO_DECODER_SET_LOW_THRESHOLD,
             size_t *level);
*/
                   rval = AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_GET_RATE_BUFFER_STATE,  &rate);
                   if (rval != 0)
                   {
                           AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_GET_RATE_BUFFER_STATE returned failure. errno = %d", errno);
                           OSSemPost(gAudioDecoder[decoder].sem);
                           return NOT_OK;
                   }
                   else
                   {
                       AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," ---- Rate buffer level now  = %d/%d", rate.currentLevel, rate.size);
                   }

                   if((rate.size - rate.currentLevel) >= number_of_bytes)
                   {
                     result = SHIMWriteAudiodata(audio_fd, audio_sample, number_of_bytes);
                     if (result == NOT_OK)
                     {
                             AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not write the audio file to the audio decoder. errno =%d",errno);
                             OSSemPost(gAudioDecoder[decoder].sem);
                             return NOT_OK;
                     }
                     else
                     {
                                if(f_loop_count_of_audio_clip != 0)
                                {
                                   f_loop_count_of_audio_clip--;
                                   AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Decrementing the number of times the audio clip is to be looped  f_loop_count_of_audio_clip = %d",f_loop_count_of_audio_clip);

                                }
                       }
                    }

                    if(rate.size > number_of_bytes)
                    {
                        low_threshold_level = number_of_bytes/2;
                    }
                    else
                    {
                        low_threshold_level= rate.size/2;
                    }
                    if((rval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_SET_LOW_THRESHOLD,&low_threshold_level))==-1)
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,LOG_ERROR,"IOCTL AUDIO_DECODER_SET_LOW_THRESHOLD failed. errno=%d",errno );
                        result=NOT_OK;
                        break;
                    }

                   temp_events = temp_events | AUDIO_DECODER_EVENT_LOW_THRESHOLD_CROSSED;
        }
        else
        {
                   AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Audio clip to be played only once. Hence not subscribing for low threshold ");
        }
        result=SHIMAudioDecoderSubscribeEvents(decoder,temp_events);
        if(result!=OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAudioDecoderSubscribeEvents  failed returned %d",result);
            break;
        }

    }while(0);

    /* Release the semaphore */
    OSSemPost(gAudioDecoder[decoder].sem);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}


/******************************************************************************
 * Function:      HDIPlaySoundFileXt
 * Inputs:         decoder - Identifies the decoder.
 *                    audio_type : Identifies the format of the audio sample data
 *                    audio_sample : pointer to the start of audio sound file
 *                    number_of_bytes : total number of bytes contained within the audio sound file
 *                    event_qualifier : event qualifier to identify this play request
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR/NO_XCONNECTION
 * Description:  This function starts playing an audio sound file using a particular decoder
 ******************************************************************************/
HDI_STATUS HDIPlaySoundFileXt(
                DEVICE_NO decoder,
                AUDIO_TYPE audio_type,
                UBYTE *audio_sample,
                ULONG number_of_bytes,
                ULONG event_qualifier)
{
    int num=0,rval;
    UBYTE err;
    int audio_fd=-1;
    HDI_STATUS result = OK;
    AudioDecoderConfigurationEx2 audio_config;  /* Local (temporary) variable, used to store the stream details (audio info) */
    XCONNECTION xConnection;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"logicalDecoder  :%d, Audio_type : %d, NoOfbytes :%d, EventQualifier : %d",decoder,audio_type,number_of_bytes,event_qualifier);

	if (!IS_VALID_LOGICAL_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"logical decoder id passed (%d). isPrimary[%d]",
         														(int)decoder, gSHIMDecoderContext[decoder].decoderContext.isPrimary);
		return PARAMETER_ERROR;
	}

    decoder	= gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

	if (!IS_VALID_AUDO_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"isPrimary[%d] decoder[%d]",
         							gSHIMDecoderContext[decoder].decoderContext.isPrimary, decoder);
		return PARAMETER_ERROR;
	}


#if 0
    result = SHIMGetDecoderXConnection(decoder,&xConnection);
    if (result != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMGetDecoderXConnection returned failure %d", result);
        return NOT_OK;
    }
#else
		xConnection = gAudioDecoder[decoder].xconnection;
#endif

    if (((audio_type != MPEG1_PES) && (audio_type != MPEG2_PES)) || (audio_sample == NULL))
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameter");
        return PARAMETER_ERROR;
    }

    if (number_of_bytes == 0)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameter. number_of_bytes passed is zero");
        return PARAMETER_ERROR;
    }

    OSSemPend(gAudioDecoder[decoder].sem,0,&err);
    if (err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
        return NOT_OK;
    }

    do
    {
	if(((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V3) && (!((((AudioDecoderCapsV3 *)(gAudioDecoder[decoder].capsEx.capability))->sources) &  AUDIO_DECODER_INPUT_MEMORY)))
        ||((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4) && (!((((AudioDecoderCapsV4 *)(gAudioDecoder[decoder].capsEx.capability))->sources) &  AUDIO_DECODER_INPUT_MEMORY)))

       ||( (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)&&(!((((AudioDecoderCapsV5 *)(gAudioDecoder[decoder].capsEx.capability))->sources) &  AUDIO_DECODER_INPUT_MEMORY)))

)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Audio Decoder does not support playing from memory");
            result = NOT_OK;
            break;
        }

        if((gAudioDecoder[decoder].core_started_decoder) && (xConnection != XCONNECTION_INVALID))
        {
            result=Demux_StartStopAudioElementryFilter(xConnection,FALSE);
            if(result!=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Demux_StartStopAudioElementryFilter Failed");
                break;
            }
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," CORE has not started the decoder, xconn = %d ",xConnection );
        }

        /* Check if the audio decoder is connected to DEMUX or MEMORY. If AudioDecoder is not connected to MEMORY,
           reconfigure the audio decoder to INPUT_MEMORY */
        if (gAudioDecoder[decoder].config.source != AUDIO_DECODER_INPUT_MEMORY)
        {
            /* If the audio decoder is connected to demux and is in running state, stop the decoder */
            if(gAudioDecoder[decoder].state == SHIM_DECODER_RUNNING)
            {
                    result = SHIMStopAudioDecoder(decoder);
                    if (result !=OK)
            {
                            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMStopAudioDecoder returned failure for decoder %d",(int)decoder);
                            result = NOT_OK;
                            break;
           }

                    /* Change the state of audio decoder to stopped */
                    gAudioDecoder[decoder].state = SHIM_DECODER_STOPPED;
            }


            /* Temporarily storing the Audio Decoder info (stream details) for restoring */
            audio_config.streamFormat = gAudioDecoder[decoder].config.streamFormat;
            audio_config.encodedFormat = gAudioDecoder[decoder].config.encodedFormat;
            audio_config.streamId = gAudioDecoder[decoder].config.streamId;

            /* Reconfigure the audio decoder to INPUT_MEMORY */
            gAudioDecoder[decoder].config.streamFormat= STREAM_FORMAT_MPEG_ES;
	    gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG;

            if(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V3)
            {
			    AudioDecoderCapsV3 *audio_caps;
                audio_caps = (AudioDecoderCapsV3 *)gAudioDecoder[decoder].capsEx.capability;
				if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
				{
					gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
				}
            }

            else if (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
            {
				AudioDecoderCapsV4 *audio_caps;
				audio_caps = (AudioDecoderCapsV4 *)gAudioDecoder[decoder].capsEx.capability;
				if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
				{
					gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
				}
            }

            else if(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)
            {
                AudioDecoderCapsV5 *audio_caps;
                audio_caps = (AudioDecoderCapsV5 *)gAudioDecoder[decoder].capsEx.capability;
                if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
                {
                    gAudioDecoder[decoder].config.encodedFormat  = AUDIO_DECODER_ENCODED_MPEG_ISO;
                }
                }
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," encodedFormat = 0x%x ",gAudioDecoder[decoder].config.encodedFormat);
            gAudioDecoder[decoder].config.streamId=AUDIO_DECODER_IGNORE_ID;
            gAudioDecoder[decoder].config.source=AUDIO_DECODER_INPUT_MEMORY;

            result=SHIMConfigureAudioDecoder(decoder);
            if (result !=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ConfigureAudioDecoder returned failure for decoder %d",(int)decoder);
                result=NOT_OK;
                break;
            }


            if((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
       ||( (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)&&((( AudioDecoderCapsV5 *)(gAudioDecoder[decoder].capsEx.capability))->features &AUDIO_DECODER_FEATURE_INLINE_TRANSCODING))
            )
            {
                int i;
                uint32_t transcode_output = 0;
                for( i = 0 ; i < SHIM_CONFIG_NUM_SPDIF_DEVICES && gSPDIFDevice[i].source == DECODED_PCM ; i++)
                {
                   /*Checking if all the spdif outputs are set to DECODED_PCM */
                }

                if(i == SHIM_CONFIG_NUM_SPDIF_DEVICES)
                {
                    if((rval=AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_TRANSCODE_CONFIGURE,&transcode_output))==-1)
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,LOG_ERROR,"IOCTL AUDIO_DECODER_TRANSCODE_CONFIGURE failed. errno=%d",errno );
                        result=NOT_OK;
                        break;
                    }
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Transcode is configured to NULL since transcoding is not required ");
                }
                else
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Transcoding is required and it is already configured ");
                }
            }


            /* Updating the Audio Decoder info (stream details) for restoring */
            /* Source is not updated here, since it will be restored when CORE calls HDIStopSoundFileXt */
		    gAudioDecoder[decoder].config.streamFormat = audio_config.streamFormat;
		    gAudioDecoder[decoder].config.encodedFormat = audio_config.encodedFormat;
		    gAudioDecoder[decoder].config.streamId=audio_config.streamId;
        }

        if (gAudioDecoder[decoder].state != SHIM_DECODER_RUNNING)
        {
            result = SHIMStartAudioDecoder(decoder);
            if (result != OK)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMStartAudioDecoder returned failure.");
                    result = NOT_OK;
                    break;
            }

            /* Change the audio decoder state to RUNNING */
            gAudioDecoder[decoder].state = SHIM_DECODER_RUNNING;
        }

        gAudioDecoder[decoder].bPlayingFromMemory = TRUE;
        gAudioDecoder[decoder].eventQualifierOfClipInMemory = event_qualifier;

        /* Get the actual fd of the audio decoder from the CDI_PROXY module */
        iCDIP_GetFD(gAudioDecoder[decoder].fd, &audio_fd);

        result=SHIMAudioDecoderSubscribeEvents(decoder,AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY);
        if(result!=OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAudioDecoderSubscribeEvents  failed returned %d",result);
            break;
        }

        while (1)
        {
            num=write(audio_fd, audio_sample, number_of_bytes);
            if (num == -1)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not write the audio file to the audio decoder. errno =%d",errno);
                    OSSemPost(gAudioDecoder[decoder].sem);
                    return NOT_OK;
            }

            number_of_bytes -= num;
            if (number_of_bytes==0)   break;
            audio_sample +=num;
        }

#if NO_CODE
        eventInfo.xconnection =0;
        eventInfo.event_qualifier=event_qualifier;
        gAudioDecoder[decoder].eventQualifierOfClipInMemory = event_qualifier;

        /* Post an event to the CORE */
        rval = OSQPostToCore(HDI_EV_AUDIO_FILE_COMPLETED_XT, &eventInfo, sizeof(eventInfo));
        if (rval!= OS_NO_ERR)
        {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned failure. result = %d",rval);
                result = NOT_OK;
                break;
        }
#endif
    }while(0);

    /* Release the semaphore */
    OSSemPost(gAudioDecoder[decoder].sem);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      HDIStopSoundFileXt
 * Inputs:         decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function stops an audio sound file currently played by the decoder.
 ******************************************************************************/
HDI_STATUS HDIStopSoundFileXt( DEVICE_NO decoder )
{
    HDI_PL_AUDIO_FILE_COMPLETED_XT eventInfo;
    HDI_STATUS result = OK;
    UBYTE err;
    int rval;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"logical decoder = %d",decoder);

	if (!IS_VALID_LOGICAL_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"logical decoder id passed (%d). isPrimary[%d]",
         														(int)decoder, gSHIMDecoderContext[decoder].decoderContext.isPrimary);
		return PARAMETER_ERROR;
	}

    decoder	= gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

	if (!IS_VALID_AUDO_DECODER(decoder))
	{
		AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"isPrimary[%d] decoder[%d]",
         							gSHIMDecoderContext[decoder].decoderContext.isPrimary, decoder);
		return PARAMETER_ERROR;
	}

    OSSemPend(gAudioDecoder[decoder].sem,0,&err);
    if (err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
        return NOT_OK;
    }

    do
    {
        if (gAudioDecoder[decoder].bPlayingFromMemory != TRUE)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No clip to stop");
            result = OK;
            break;
        }

        if (gAudioDecoder[decoder].state == SHIM_DECODER_RUNNING)
        {
            /* Stop the audio decoder */
            result = SHIMStopAudioDecoder(decoder);
            if (result !=OK)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMStopAudioDecoder returned failure for decoder %d",(int)decoder);
                    result = NOT_OK;
                    break;
            }

            /* Change the state of the audio decoder to STOPPED */
            gAudioDecoder[decoder].state = SHIM_DECODER_STOPPED;
        }

        /* Clear the Subscribed Events */
        result = SHIMAudioDecoderSubscribeEvents(decoder,0);
        if (result !=OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAudioDecoderSubscribeEvents returned failure for decoder %d",(int)decoder);
            result = NOT_OK;
            break;
        }

#if NO_CODE
        /* Reconfigure the audio decoder source as demux */
        if (gAudioDecoder[decoder].config.source != AUDIO_DECODER_INPUT_DEMUX)
        {
            gAudioDecoder[decoder].config.streamFormat = STREAM_FORMAT_MPEG_PES;
	    gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG;

            if(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V3)
            {
			    AudioDecoderCapsV3 *audio_caps;
                audio_caps = (AudioDecoderCapsV3 *)gAudioDecoder[decoder].capsEx.capability;
				if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
				{
					gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
				}
            }

            else if (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
            {
				AudioDecoderCapsV4 *audio_caps;
				audio_caps = (AudioDecoderCapsV4 *)gAudioDecoder[decoder].capsEx.capability;
				if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
				{
					gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
				}
            }

            else if(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)
            {
                AudioDecoderCapsV5 *audio_caps;
                audio_caps = (AudioDecoderCapsV5 *)gAudioDecoder[decoder].capsEx.capability;
                if (audio_caps->encodedFormats & AUDIO_DECODER_ENCODED_MPEG_ISO)
                {
                    gAudioDecoder[decoder].config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG_ISO;
                }
                }
			AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," encodedFormat = 0x%x ", gAudioDecoder[decoder].config.encodedFormat);
            gAudioDecoder[decoder].config.streamId=AUDIO_DECODER_IGNORE_ID;
            gAudioDecoder[decoder].config.source=AUDIO_DECODER_INPUT_DEMUX;

            result=SHIMConfigureAudioDecoder(decoder);
            if (result !=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ConfigureAudioDecoder returned failure for decoder %d",(int)decoder);
                result=NOT_OK;
                break;
            }

        }
#endif

        if (gAudioDecoder[decoder].bPlayingFromMemory == TRUE)
        {
            eventInfo.xconnection =0;
            eventInfo.event_qualifier=gAudioDecoder[decoder].eventQualifierOfClipInMemory;
            rval = OSQPostToCore(HDI_EV_AUDIO_FILE_COMPLETED_XT, &eventInfo, sizeof(eventInfo));
            if (rval != OS_NO_ERR)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned failure. result = %d",rval);
                result = NOT_OK;
                break;
            }
            gAudioDecoder[decoder].bPlayingFromMemory = FALSE;
        }


        result=SHIMRestoreServiceAudio(decoder);
        if(result!=OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMRestoreServiceAudio failed");
            break;

        }

    }while (0);

    /* Release the semaphore */
    OSSemPost(gAudioDecoder[decoder].sem);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));

    return OK;
}

/******************************************************************************
 * Function:      HDISetAC3DynamicRangeMode
 * Inputs:         mode - Identifies the compression mode to be selected.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This function enables the core to control the AC3 dynamic range mode.
 ******************************************************************************/
HDI_STATUS HDISetAC3DynamicRangeMode(AC3_DYN_RANGE mode)
{
#ifdef ENABLE_LP64_SUPPORT
    intptr_t decoder =0, audioMode=-1;
#else
	int decoder =0, audioMode=-1;
#endif
    int rv=OK;
    UBYTE err;
    HDI_STATUS result =OK;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Mode :%d",mode);

    OSSemPend(gAudioDecoder[decoder].sem,0,&err);
    if (err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
        return NOT_OK;
    }

    if (gAudioDecoder[decoder].state != SHIM_DECODER_STOPPED)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Audio decoder should be stopped before Dynamic range can be configured");
        OSSemPost(gAudioDecoder[decoder].sem);
        return NOT_OK;
    }

    switch (mode)
    {
    case LINE_MODE:
        audioMode=AUDIO_DECODER_COMPRESSION_LINE_MODE;
        break;
    case RF_MODE:
        audioMode=AUDIO_DECODER_COMPRESSION_RF_MODE;
        break;
    case AC3_NO_COMPRESSION:
    default:
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Parameter error. mode = %d",mode);
        OSSemPost(gAudioDecoder[decoder].sem);
        return PARAMETER_ERROR;
    }

    rv = AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd,AUDIO_DECODER_SET_COMPRESSION_MODE,(void *)audioMode);
    if (rv != 0)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_SET_COMPRESSION_MODE returned error. errno = %d",errno);
        result = NOT_OK;
    }

    /* Release the semaphore */
    OSSemPost(gAudioDecoder[decoder].sem);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      HDISetDolbyDigitalOpMode
 * Inputs:         mode - Indicates which operational mode has to be selected
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This function enables the core to control the DOLBY Digital Operational mode.
 ******************************************************************************/
HDI_STATUS HDISetDolbyDigitalOpMode(DOLBY_OP_MODE mode)
{
    HDI_STATUS retval = OK;
    XCONNECTION xConnection;
    bool isOpModeFailed=FALSE;
    UBYTE err;
	#ifdef ENABLE_LP64_SUPPORT
    intptr_t aMode=-1;
	#else
    int aMode=-1;
	#endif

    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    bool decoder_stopped=FALSE;
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif
    MS_ITEM_STATE item_state = MS_ITEM_STATE_INVALID;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Mode  :%d",mode);

      OSSemPend(gAudioDecoder[DEC_0].sem,0,&err);
      if (err != OS_NO_ERR)
      {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",DEC_0);
        return NOT_OK;
     }

    do
    {
#if 0
    retval = SHIMGetDecoderXConnection(DEC_0,&xConnection);
    if (retval != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMGetDecoderXConnection returned failure");
        break;
    }
#else
	xConnection = gAudioDecoder[DEC_0].xconnection;
#endif

    /* Core will call this API for NULL Xconnection to get the information about feature supported or not so in this we will just return OK*/
    if (xConnection == XCONNECTION_INVALID)
    {
        AUDIODECODER_DBG(ALL_FEATURES,LOG_WARNING,"No XConnection is associated to the decoder (%u)",DEC_0);
        retval = OK;
        break;
    }

    retval = COREResolveXconnectionXt(xConnection,
                &x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);

    if(retval != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %u", retval);
        break;
    }

    if ((mode != ENHANCE_LINE_STEREO) && (mode != ENHANCE_RF) && (mode != ENHANCE_LINE_MONO))
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid mode passed. mode = %d",mode);
        retval=PARAMETER_ERROR;
        break;
    }

    if (mode == ENHANCE_RF)
    {
        aMode=AUDIO_DECODER_COMPRESSION_RF_MODE;
    }
    else
    {
        aMode=AUDIO_DECODER_COMPRESSION_LINE_MODE;
    }

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
	  retval =  COREGetProducerDevInfo(
	   					xConnection,
	   					&prod_dev_type,
	   					&prod_sub_type);

	     if (OK != retval )
	     {
		   AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",xConnection);
	        break;
	     }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) )*/

    if( aMode != gAudioDecoder[DEC_0].mode)
    {
        if (gAudioDecoder[DEC_0].state != SHIM_DECODER_STOPPED)
        {

        if((x_prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
		  	|| ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
		 )
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_AUDIO FALSE ",xConnection);
                if((retval = HDI2MSItemControlComponent(xConnection, SHIM_HDI2MS_AUDIO, FALSE)) != OK)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemControlComponent() failed, result = %u\n", retval);
                    retval=NOT_OK;
                    break;
                }
                else
                {
                    decoder_stopped=TRUE;
                    gAudioDecoder[DEC_0].state = SHIM_DECODER_STOPPED;

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                    if (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS
                         || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE)
                    {
                        retval = HDI2MSGetItemState(xConnection, &item_state);
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Item run status : %d,  retval = %d\n", item_state, retval);

                        if(retval != OK)
                        {
                             AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "HDI2MSGetItemState() FAILED !!! ");
                             break;
                        }

                        if( item_state == MS_ITEM_RUNNING )
                        {
                            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Calling dashAudioPidChangeSuspendPlayback\n");
                            retval = dashAudioPidChangeSuspendPlayback(x_cons_dev_no, xConnection);
                            if(retval != OK)
                            {
                                 AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, " dashAudioPidChangeSuspendPlayback failed  \n");
                                 break;
                            }
                            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Item is successfully stopped before start configuring the audio decoder.\n");
                        }
                        else
                        {
                            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Item is not in running state. So not stopping.\n");
                        }
                    }
                    else
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, " Not a NOT NON_TS xconnection. So no need to stop MS\n");
                    }
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                }
            }
            else
            {

                /*stop the decoder if it is running*/
                retval = AUDIODECODER_IOCTL(gAudioDecoder[DEC_0].fd, AUDIO_DECODER_STOP, NULL);

                if(retval != 0)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"AUDIO_DECODER_STOP ioctl failed, errno = %d\n", errno);
                    retval = NOT_OK;
                    break;
                }
                else
                {
                    decoder_stopped=TRUE;
                    gAudioDecoder[DEC_0].state = SHIM_DECODER_STOPPED;
                }
            }
        }

        retval = AUDIODECODER_IOCTL(gAudioDecoder[DEC_0].fd,AUDIO_DECODER_SET_COMPRESSION_MODE,(void *)aMode);
        if (retval != 0)
        {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_SET_COMPRESSION_MODE returned error. errno = %d",errno);
                isOpModeFailed=TRUE;
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio decoder compression mode successfully set to %d",aMode);
            gAudioDecoder[DEC_0].mode=aMode;
            retval= SHIMConfigureAudioDecoder(DEC_0);
            if(retval != OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISetDolbyDigitalOpMode: ConfigureAudioDecoder failed retval %d\n",retval);
                isOpModeFailed=TRUE;

            }
        }
        if(decoder_stopped) /**if i stopped the decoder, i ll start it back*/
        {

        if((x_prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
		  	|| ((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
		 )
            {
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
                if (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS
                         || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE)
                {
                    retval = HDI2MSGetItemState(xConnection, &item_state);
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Item run status : %d,  retval = %d\n", item_state, retval);

                    if(retval != OK)
                    {
                         AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "HDI2MSGetItemState() FAILED !!! Unable to proceed.");
                         break;
                    }

                    if( item_state == MS_ITEM_STOPPED )
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling dashAudioPidChangeResumePlayback() for xcon:%d",xConnection);
                        retval = dashAudioPidChangeResumePlayback(x_cons_dev_no, xConnection);
                        if(retval != OK)
                        {
                             AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR, " dashAudioPidChangeResumePlayback failed.Unable to proceed. \n");
                             break;
                        }
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Item is successfully run after configuring audio decoder.\n");
                    }
                    else
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "Item is not in stopped state. So not running it.\n");
                    }
                }
                else
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, " Not a NOT NON_TS xconnection. So no need to run MS\n");
                }
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_AUDIO TRUE ",xConnection);
                if((retval = HDI2MSItemControlComponent(xConnection, SHIM_HDI2MS_AUDIO, TRUE)) != OK)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDI2MSItemControlComponent() failed, result = %u\n", retval);
                    retval = NOT_OK;
                    break;
                }
                else
                {
                    gAudioDecoder[DEC_0].state = SHIM_DECODER_RUNNING;
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"HDI2MSItemControlComponent success!\n");
                }
            }
            else
            {
                retval = AUDIODECODER_IOCTL(gAudioDecoder[DEC_0].fd, AUDIO_DECODER_START_EX, NULL);
                if(retval != 0)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"AUDIO_DECODER_START ioctl failed, errno = %d\n", errno);
                    retval = NOT_OK;
                    break;
                }
                else
                {
                    gAudioDecoder[DEC_0].state = SHIM_DECODER_RUNNING;
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_DECODER_START success\n");
                }
            }


        }

    }
        /* abhiram: AUDIO_MIXER_CONFIGURE cannot be done when the mixer is in attached state */
        #ifdef REVISIT
        if (mode == ENHANCE_LINE_STEREO)
        {
               retval = SHIMAODownMixControl(PRIMARY_AUDIO_MIXER_ID,AUDIO_MIXER_DOWNMIX_OVERRIDE_DOLBY_LT_RT);
               if (retval != OK)
               {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to configure the mixer to DOLBY_LT_RT");
                    break;
               }
        }
        else
        {
               retval = SHIMAODownMixControl(PRIMARY_AUDIO_MIXER_ID,AUDIO_MIXER_DOWNMIX_OVERRIDE_DOLBY_LO_RO);
               if (retval != OK)
               {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to configure the mixer to DOLBY_LO_RO");
                    break;
               }
        }
        #endif
    }while (0);

    OSSemPost(gAudioDecoder[DEC_0].sem);
    if(isOpModeFailed)
    {
    retval=NOT_OK;
    }

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}


/****************************************************************************/
/*  FUNCTION    :   SHIMRestoreServiceAudio()                                    */
/*  DESCRIPTION :   Thid function restores actual Audio service after        */
/*                     completion of audio sound playback                    */
/*  INPUTS      :   decoder : Decoder ID of the decoder                      */
/*  VALID RANGE :   None                                                     */
/*  OUTPUTS     :   None.                                                    */
/*  RETURNS     :   HDI_STATUS                                               */
/*                      OK - Success                                         */
/*                      NOT_OK                                               */
/*                      FEATURE_NOT_SUPPORTED                                */
/*                      NO_XCONNECTION                                       */
/*  NOTES       :   None    .                                                */
/*  Called By   :   SHIM                                                     */
/****************************************************************************/
static HDI_STATUS SHIMRestoreServiceAudio (DEVICE_NO decoder )
{
    int rval;
    HDI_STATUS status=OK;
    XCONNECTION xconnection;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d",decoder);

    do
    {
        if(gAudioDecoder[decoder].state == SHIM_DECODER_RUNNING)
        {
            rval = SHIMStopAudioDecoder(decoder);
            if(rval != 0)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMStopAudioDecoder failed");
                status=NOT_OK;
                break;
            }
            else
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMStopAudioDecoder success");
                gAudioDecoder[decoder].state = SHIM_DECODER_STOPPED;
            }
        }

        gAudioDecoder[decoder].config.source=AUDIO_DECODER_INPUT_DEMUX;

        if(AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_CONFIGURE_EX2, &gAudioDecoder[decoder].config))
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"AUDIO_DECODER_CONFIGURE_EX ioctl failed");
            status=NOT_OK;
            break;
        }

        if(gAudioDecoder[decoder].core_started_decoder &&  gAudioDecoder[decoder].state==SHIM_DECODER_STOPPED)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Starting Audio decoder");

#if 0
            rval = SHIMGetDecoderXConnection(decoder,&xconnection);
            if (rval != OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMGetDecoderXConnection returned failed");
                status=NOT_OK;
                break;
            }
#else
	    xconnection = gAudioDecoder[decoder].xconnection;
#endif

            status=Demux_StartStopAudioElementryFilter(xconnection,TRUE);
            if(status!=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Demux_StartStopAudioElementryFilter Failed ");
                status=NOT_OK;
                break;
            }

            rval = SHIMStartAudioDecoder(decoder);
            if(rval != 0)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMStartAudioDecoder() failed");
                status=NOT_OK;
                break;
            }
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMStartAudioDecoder success");
            gAudioDecoder[decoder].state = SHIM_DECODER_RUNNING;
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMStartAudioDecoder not required \
                            core_started_decoder : %d  Audio decoder state : %d",
                            gAudioDecoder[decoder].core_started_decoder ,
                            gAudioDecoder[decoder].state);
        }
    }while(0);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((status == OK)?"SUCCESS":"ERROR"));
    return status;
}


/*****************************************************************************************
 * Function:      SHIMAudioDecoderEventHandler()
 * Inputs:        h_device	    : Device instance referred by CDI Proxy
                  p_user_data   : Data given at the time of Subscription
                  events        : Audio decoder events received from CDI Proxy
 * Ouputs:        None
 * Returns:       OK
 * Description:   This is a callback routine invoked by CDI Proxy for audio decoder events.
                  This function notifies the DecoderTask about the audio events.
 *****************************************************************************************/
void SHIMAudioDecoderEventHandler(int h_device, void * p_user_data, int events)
{
    OSMsg *msg;
    UBYTE err =OS_NO_ERR;
    HDI_STATUS status = OS_NO_ERR;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Event  :0x%x",events);

    /*we got some events.. post them to decoder queue*/

    msg = OSGetMsgBuffer(sizeof(events), &err);
    if (err == OS_NO_ERR)
    {
        memcpy(msg->msg_pl, &events, sizeof(events));

        status = OSQPost(SHIM_DECODER_QUEUE, msg, OSGetTaskID(), DECODER_PRIORITY, AUDIO_DECODER_EVENT);
        if(status != OS_NO_ERR)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Posting to SHIM_DECODER_QUEUE failed, error = %d event : 0x%x  ",status,events);
            OSFreeMsgBuffer(msg);
        }
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSGetMsgBuffer failed  returned = %d ",err);
    }
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((status == OK)?"SUCCESS":"ERROR"));
    return;
}


/******************************************************************************
 * Function:      SHIMAudioDecoderSubscribeEvents
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will subscribe to events with the Audio decoder device.
 ******************************************************************************/
HDI_STATUS SHIMAudioDecoderSubscribeEvents(DEVICE_NO decoder, int events )
{
    int proxy_return = CDIP_NOT_OK;
    fp_DEVICE_EVENT_HANDLER decoderEventsHd = SHIMAudioDecoderEventHandler;
    HDI_STATUS retval =OK;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /* CDI_PROXY will be polling the Audio decoder device and SHIM will register a callback with CDI_PROXY for events from Audio decoder */
    proxy_return = iCDIP_AddDeviceMonitor (gAudioDecoder[decoder].fd,events,
              NULL,0,decoderEventsHd);
    if (CDIP_NOT_OK  == proxy_return)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not subscribe to Audio decoder events using CDI_PROXY.");
        retval= NOT_OK;
    }
    else
    {
        proxy_return= iCDIP_ActivateMonitor(gAudioDecoder[decoder].fd);
        if (CDIP_NOT_OK  == proxy_return)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"iCDIP_ActivateMonitor failed  returned = %d",proxy_return);
            retval= NOT_OK;
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio decoder events are succesfully activated");
        }
    }

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((proxy_return == CDIP_OK)?"SUCCESS":"ERROR"));
    return retval;
}


/******************************************************************************
 * Function:      audiodecoder_proc_read_handler
 * Inputs:         buffer into which the audio decoder details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for audio decoder device.
 *                    This would be invoked when the user is interested in the state of the audio decoder device.
 ******************************************************************************/
void audiodecoder_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int i,buf_len=0;
    UBYTE err;
    XCONNECTION xConnection;

    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
               buf_len += sprintf(buf+buf_len,"\t If arguments are not passed, this will return all the details regarding the audiodecoder\n");
               buf_len += sprintf(buf+buf_len,"\t Following arguments are valid. [help/state/capabilities].\n");
               buf_len += sprintf(buf+buf_len,"\t [state] - Displays the state of the audiodecoder \n ");
               buf_len += sprintf(buf+buf_len,"\t [capabilities] - Displays the capabilities along with the xconnection, configured params\n ");

        }
        else if (!strcmp(arglist,"state"))
        {
              for (i=0;i<MAX_NO_AUDIO_DECODER;i++)
              {
#if 1
                  SHIMGetDecoderXConnection(i,&xConnection);
#else
                 audioDecoder = gSHIMDecoderContext[i].decoderContext.AudioDecoderNr;
                 xConnection = gAudioDecoder[audioDecoder].xconnection;
#endif
                  OSSemPend(gAudioDecoder[i].sem,0,&err);
                  if (err != OS_NO_ERR)
                  {
                          AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",i);
                          buf_len += sprintf(buf+buf_len,"Failed to acquire the semaphore for decoder %d",i);
                          return;
                  }

                  buf_len += sprintf(buf+buf_len,"Audio Decoder: %d \r\n",i);
                  buf_len += sprintf(buf+buf_len,"\t State: %s \r\n",decoder_state_to_string(gAudioDecoder[i].state));
                  buf_len += sprintf(buf+buf_len,"\t XConnection: %lu \r\n",xConnection);

                  OSSemPost(gAudioDecoder[i].sem);
              }
        }
        else if (!strcmp(arglist,"capabilities"))
        {
             for (i=0;i<MAX_NO_AUDIO_DECODER;i++)
             {
#if 1
                 SHIMGetDecoderXConnection(i,&xConnection);
#else
                 xConnection = gSHIMDecoderContext[i].decoderContext.AudioDecoderNr;
#endif

                 OSSemPend(gAudioDecoder[i].sem,0,&err);
                 if (err != OS_NO_ERR)
                 {
                         AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",i);
                         buf_len += sprintf(buf+buf_len,"Failed to acquire the semaphore for decoder %d",i);
                         return;
                 }

		     if(gAudioDecoder[i].capsEx.version == AUDIO_DECODER_CAP_V3)
		     {
		  	     AudioDecoderCapsV3 *audio_caps;
			     audio_caps = (AudioDecoderCapsV3 *)gAudioDecoder[i].capsEx.capability;
                 buf_len += sprintf(buf+buf_len,"Audio Decoder: %d \r\n",i);
                 buf_len += sprintf(buf+buf_len,"\t XConnection: %lu \r\n",xConnection);
                 buf_len += sprintf(buf+buf_len,"\t Capabilities: StreamFormats 0x%x, EncodedFormats 0x%x \r\n",audio_caps->streamFormats,audio_caps->encodedFormats);
                 buf_len += sprintf(buf+buf_len,"\t Configured Params: Source 0x%x, StreamFormat 0x%x, EncodedFormat 0x%x  \r\n",gAudioDecoder[i].config.source,gAudioDecoder[i].config.streamFormat,gAudioDecoder[i].config.encodedFormat);

                 OSSemPost(gAudioDecoder[i].sem);

		     }

		     else if (gAudioDecoder[i].capsEx.version == AUDIO_DECODER_CAP_V4)
		     {
			     AudioDecoderCapsV4 *audio_caps;
			     audio_caps = (AudioDecoderCapsV4 *)gAudioDecoder[i].capsEx.capability;
                 buf_len += sprintf(buf+buf_len,"Audio Decoder: %d \r\n",i);
                 buf_len += sprintf(buf+buf_len,"\t XConnection: %lu \r\n",xConnection);
                 buf_len += sprintf(buf+buf_len,"\t Capabilities: StreamFormats 0x%x, EncodedFormats 0x%x \r\n",audio_caps->streamFormats,audio_caps->encodedFormats);
                 buf_len += sprintf(buf+buf_len,"\t Configured Params: Source 0x%x, StreamFormat 0x%x, EncodedFormat 0x%x  \r\n",gAudioDecoder[i].config.source,gAudioDecoder[i].config.streamFormat,gAudioDecoder[i].config.encodedFormat);

                 OSSemPost(gAudioDecoder[i].sem);
		     }


                else  if(gAudioDecoder[i].capsEx.version == AUDIO_DECODER_CAP_V5)
                 {
                    AudioDecoderCapsV5 *audio_caps;
                    audio_caps = (AudioDecoderCapsV5 *)gAudioDecoder[i].capsEx.capability;
                    buf_len += sprintf(buf+buf_len,"Audio Decoder: %d \r\n",i);
                    buf_len += sprintf(buf+buf_len,"\t XConnection: %lu \r\n",xConnection);
                    buf_len += sprintf(buf+buf_len,"\t Capabilities: StreamFormats 0x%x, EncodedFormats 0x%x \r\n",audio_caps->streamFormats,audio_caps->encodedFormats);
                    buf_len += sprintf(buf+buf_len,"\t Configured Params: Source 0x%x, StreamFormat 0x%x, EncodedFormat 0x%x  \r\n",gAudioDecoder[i].config.source,gAudioDecoder[i].config.streamFormat,gAudioDecoder[i].config.encodedFormat);
                    OSSemPost(gAudioDecoder[i].sem);
                 }
             }
        }

    }
    else
    {
        for (i=0;i<MAX_NO_AUDIO_DECODER;i++)
        {
#if 1
            SHIMGetDecoderXConnection(i,&xConnection);
#else
            xConnection = gSHIMDecoderContext[i].decoderContext.AudioDecoderNr;
#endif

            OSSemPend(gAudioDecoder[i].sem,0,&err);
            if (err != OS_NO_ERR)
            {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",i);
                    buf_len += sprintf(buf+buf_len,"Failed to acquire the semaphore for decoder %d",i);
                    return;
            }

		     if(gAudioDecoder[i].capsEx.version == AUDIO_DECODER_CAP_V3)
		     {
		  	     AudioDecoderCapsV3 *audio_caps;
			     audio_caps = (AudioDecoderCapsV3 *)gAudioDecoder[i].capsEx.capability;
            buf_len += sprintf(buf+buf_len,"Audio Decoder: %d \r\n",i);
            buf_len += sprintf(buf+buf_len,"\t State: %s \r\n",decoder_state_to_string(gAudioDecoder[i].state));
            buf_len += sprintf(buf+buf_len,"\t XConnection: %d \r\n",(int)xConnection);
            buf_len += sprintf(buf+buf_len,"\t Capabilities: StreamFormats 0x%x, EncodedFormats 0x%x \r\n",audio_caps->streamFormats,audio_caps->encodedFormats);
            buf_len += sprintf(buf+buf_len,"\t Configured Params: Source 0x%x, StreamFormat 0x%x, EncodedFormat 0x%x  \r\n",gAudioDecoder[i].config.source,gAudioDecoder[i].config.streamFormat,gAudioDecoder[i].config.encodedFormat);
            buf_len += sprintf(buf+buf_len,"\t PlayingFromMemory: %s \r\n",(gAudioDecoder[i].bPlayingFromMemory == TRUE)?"TRUE":"FALSE");

            OSSemPost(gAudioDecoder[i].sem);
		     }

		     else if (gAudioDecoder[i].capsEx.version == AUDIO_DECODER_CAP_V4)
		     {
			     AudioDecoderCapsV4 *audio_caps;
			     audio_caps = (AudioDecoderCapsV4 *)gAudioDecoder[i].capsEx.capability;
            buf_len += sprintf(buf+buf_len,"Audio Decoder: %d \r\n",i);
            buf_len += sprintf(buf+buf_len,"\t State: %s \r\n",decoder_state_to_string(gAudioDecoder[i].state));
            buf_len += sprintf(buf+buf_len,"\t XConnection: %d \r\n",(int)xConnection);
            buf_len += sprintf(buf+buf_len,"\t Capabilities: StreamFormats 0x%x, EncodedFormats 0x%x \r\n",audio_caps->streamFormats,audio_caps->encodedFormats);
            buf_len += sprintf(buf+buf_len,"\t Configured Params: Source 0x%x, StreamFormat 0x%x, EncodedFormat 0x%x  \r\n",gAudioDecoder[i].config.source,gAudioDecoder[i].config.streamFormat,gAudioDecoder[i].config.encodedFormat);
            buf_len += sprintf(buf+buf_len,"\t PlayingFromMemory: %s \r\n",(gAudioDecoder[i].bPlayingFromMemory == TRUE)?"TRUE":"FALSE");

            OSSemPost(gAudioDecoder[i].sem);
		     }

                        else  if(gAudioDecoder[i].capsEx.version == AUDIO_DECODER_CAP_V5)
                         {
                            AudioDecoderCapsV5 *audio_caps;
                            audio_caps = (AudioDecoderCapsV5 *)gAudioDecoder[i].capsEx.capability;
                            buf_len += sprintf(buf+buf_len,"Audio Decoder: %d \r\n",i);
                            buf_len += sprintf(buf+buf_len,"\t XConnection: %lu \r\n",xConnection);
                            buf_len += sprintf(buf+buf_len,"\t Capabilities: StreamFormats 0x%x, EncodedFormats 0x%x \r\n",audio_caps->streamFormats,audio_caps->encodedFormats);
                            buf_len += sprintf(buf+buf_len,"\t Configured Params: Source 0x%x, StreamFormat 0x%x, EncodedFormat 0x%x  \r\n",gAudioDecoder[i].config.source,gAudioDecoder[i].config.streamFormat,gAudioDecoder[i].config.encodedFormat);
                            OSSemPost(gAudioDecoder[i].sem);
                         }
        }
    }
	return;
}


/******************************************************************************
 * Function:      SHIMHandleAudioDecoderEvents()
 * Inputs:        decoder	    :	Decoder instance
                  events        : Audio decoder events received from CDI Proxy
 * Ouputs:        None
 * Returns:       OK
 * Description:   This function performs the neccesary actions to handle the Audio
                  decoder events
 ******************************************************************************/
HDI_STATUS SHIMHandleAudioDecoderEvents(int decoder,int events)
{
    HDI_STATUS status=OK;
    HDI_PL_AUDIO_FILE_COMPLETED_XT eventInfo;
    int rval, temp_events;
    int audio_fd=-1;
    AudioDecoderRateBufferState rate;

    UBYTE err;

        OSSemPend(gAudioDecoder[decoder].sem,0,&err);
        if (err!=OS_NO_ERR)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)decoder);
            return NOT_OK;
        }

    do
    {
        if((events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY) && (f_loop_count_of_audio_clip != 0))
        {

            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY");
            eventInfo.xconnection =XCONNECTION_INVALID;;
            eventInfo.event_qualifier=  gAudioDecoder[decoder].eventQualifierOfClipInMemory;

            rval= OSQPostToCore(HDI_EV_AUDIO_FILE_COMPLETED_XT, &eventInfo, sizeof(eventInfo));
            if(rval!= OS_NO_ERR)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore failed");
                status=NOT_OK;
                break;
            }

            status=SHIMAudioDecoderSubscribeEvents(decoder,0);
            if(status!=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAudioDecoderSubscribeEvents  failed returned %d",status);
                break;
            }

            gAudioDecoder[decoder].bPlayingFromMemory=FALSE;

            status=SHIMRestoreServiceAudio(decoder);
            if(status!=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMRestoreServiceAudio failed");
                break;

            }
        }
	    else if ((events & AUDIO_DECODER_EVENT_LOW_THRESHOLD_CROSSED) || ((events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY) && (f_loop_count_of_audio_clip == 0)))
	{
			if (gAudioDecoder[decoder].state != SHIM_DECODER_RUNNING)
			{
				AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"AudioDecoder is already in the stopped condition");
			}
            else if((f_loop_count_of_audio_clip ==0) || ( f_loop_count_of_audio_clip > 1 ))
             {
                          iCDIP_GetFD(gAudioDecoder[decoder].fd, &audio_fd);

                          rval = AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_GET_RATE_BUFFER_STATE,  &rate);
                          if (rval != 0)
                          {
                                  AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_GET_RATE_BUFFER_STATE returned failure. errno = %d", errno);
                                  status=NOT_OK;
                                  break;

                          }
                          else
                          {
                              AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," ---- Rate buffer level now  = %d/%d", rate.currentLevel, rate.size);
                          }

                          if(temp_audio_sample == (f_audio_sample + f_audio_clip_bytes))
                          {
                              audio_bytes_written = 0;
                              temp_audio_sample = f_audio_sample;

                          }

                          if(temp_audio_sample == f_audio_sample)
                          {
                              if((rate.size - rate.currentLevel) < f_audio_clip_bytes)
                              {
                                  audio_bytes_written = (rate.size - rate.currentLevel);
                              }
                              else
                              {
                                  audio_bytes_written = f_audio_clip_bytes;
                              }
                          }
                          else
                          {
                              if((rate.size - rate.currentLevel) < (f_audio_clip_bytes - (temp_audio_sample - f_audio_sample)))
                              {
                                  audio_bytes_written = (rate.size - rate.currentLevel);
                              }
                              else
                              {
                                  audio_bytes_written = (f_audio_clip_bytes - (temp_audio_sample - f_audio_sample));
                              }
                          }

                          status = SHIMWriteAudiodata(audio_fd, temp_audio_sample, audio_bytes_written);
                          if (status == NOT_OK)
                          {
                                  AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not write the audio file to the audio decoder. errno =%d",errno);
                                  break;
                          }
                          else
                          {
                                   temp_audio_sample += audio_bytes_written;

                                   if(temp_audio_sample == (f_audio_sample + f_audio_clip_bytes))
                                   {
                                       /* if  not 0!!!*/
                                        if(f_loop_count_of_audio_clip != 0)
                                       {
                                            f_loop_count_of_audio_clip--;
                                            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Decrementing the loop count of audio clip f_loop_count_of_audio_clip =  %d ",f_loop_count_of_audio_clip);
                                       }
                                       else
                                       {

                                            rval = AUDIODECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_GET_RATE_BUFFER_STATE,  &rate);
                                            if (rval != 0)
                                            {
                                                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL AUDIO_DECODER_GET_RATE_BUFFER_STATE returned failure. errno = %d", errno);
                                                    status=NOT_OK;
                                                    break;

                                            }
                                            else
                                            {
                                                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," ---- Rate buffer level now  = %d/%d", rate.currentLevel, rate.size);
                                            }

                                            if((rate.size - rate.currentLevel) >= f_audio_clip_bytes)
                                            {
                                                status = SHIMWriteAudiodata(audio_fd, f_audio_sample, f_audio_clip_bytes);
                                                if (status == NOT_OK)
                                                {
                                                     AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not write the audio file to the audio decoder. errno =%d",errno);
                                                     break;
                                                }
                                            }
                                       }
                                   }

                          }

                        temp_events = AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY | AUDIO_DECODER_EVENT_LOW_THRESHOLD_CROSSED;
                        status=SHIMAudioDecoderSubscribeEvents(decoder,temp_events);
                        if(status!=OK)
                        {
                            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAudioDecoderSubscribeEvents  failed returned %d",status);
                            break;
                        }

             }
            else
            {
                       AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW," Audio clip to be played the once more (last Loop). Hence not subscribing for low threshold ");
            }
        }

    }while(0);
     err = (UBYTE)OSSemPost(gAudioDecoder[decoder].sem);

     if (err!=OS_NO_ERR)
     {
         AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to release the semaphore for decoder %d",(int)decoder);
         return NOT_OK;
     }

    return status;
}

#if NO_CODE
/*USE this only for NO_SAMPLES_TO_PLAY to detect the completion of a sound file*/

/******************************************************************************
 * Function:      poll_for_audio_decoder_events
 * Inputs:         file descriptor for the audio decode
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for audio decoder device.
 *                    This would be invoked when the user is interested in the state of the audio decoder device.
 ******************************************************************************/
HDI_STATUS  poll_for_audio_decoder_events(int audio_fd ,int decoder,int timeout)
{
        struct pollfd pollfds[1];
        int rval;
        int num_fd=0;
        int events=0;
        HDI_STATUS status=OK;
        HDI_PL_AUDIO_FILE_COMPLETED_XT eventInfo;
        UBYTE  err;

        pollfds[num_fd].fd=audio_fd;
        pollfds[num_fd].events = POLLPRI;
        pollfds[num_fd].revents = 0;

         rval = poll(pollfds, 1, timeout); /* poll for events */
         if ((rval > 0) && ((pollfds[num_fd].revents & POLLPRI) != 0))
         {
                  OSSemPend(gAudioDecoder[decoder].sem, 0 , &err);
                  if(err != OS_NO_ERR)
                  {
                       AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPend audio_decoder[%d].sem failed ",decoder);
                       status =NOT_OK;
                  }
                  else
                  {
                     rval = AUDIO_DECODER_IOCTL(gAudioDecoder[decoder].fd, AUDIO_DECODER_GET_EVENTS, &events);
			if(rval == -1)
			{
				 AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"AUDIO_DECODER_GET_EVENTS ioctl failed, errno = %d", errno);
                            status=NOT_OK;
			}
                     else
                     {
                            if(events & AUDIO_DECODER_EVENT_NO_SAMPLES_TO_PLAY)
                             {
                                    eventInfo.xconnection =XCONNECTION_INVALID;;
                                    eventInfo.event_qualifier=	gAudioDecoder[decoder].event_qualifier;
                                    rval= OSQPostToCore(HDI_EV_AUDIO_FILE_COMPLETED_XT, &eventInfo, sizeof(eventInfo));
                                    if(rval!= OS_NO_ERR)
                                    {
                                    	AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore failed..");
                                     	status=NOT_OK;
                                    }
                                    gAudioDecoder[decoder].playingClip=FALSE;
                                }
                     }
                      OSSemPost(gAudioDecoder[decoder].sem);
                }
         }
         else if(rval == 0)
         {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Poll timed out..");
                status=NOT_OK;
         }
         else if(rval < 0)
         {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Poll returned failure %d",errno);
                status=NOT_OK;
         }
         return status;
}
#endif

