#include "ucos.h"

/* NDS include files */
#include "hditype.h"
#include "xtvtypes.h"
#include "bstd.h"
#include "type.h"
#include "bkni.h"
#include "hdiaudio.h"
#include "hdievent.h"
#include "bcmtaskpriority.h"
#include "nexus_platform.h"
#include "nexus_simple_audio_decoder.h"
#include "nexus_simple_audio_playback.h"
#include "nexus_audio_output.h"
#include "nexus_audio_input.h"
#include "nexus_audio_dac.h"
#include "nexus_spdif_output.h"
#include "nexus_playpump.h"
#include "hdidemux_impl.h"
#include "hdivideo_impl.h"
#include "hdiscart_impl.h"
#include "ntimer.h"
#include "OneKhzTonePcmData.h"
#include "bspcfg.h"
#include "bcmastm.h"
#include "nxclient_global.h"

//#define PCM_PLAYBACK_SUPPORT

#include "diagout.h"

BDBG_MODULE(hdiaudio);

//SHISHIRA_CHANGES
#include "hdivideo.h"

#ifdef _DEBUG
#define DBG_MSG_AUDIO(X)		NEXUS_SHIM_MSG(X)
#define DBG_WRN_AUDIO(X) 		NEXUS_SHIM_WRN(X)
#define DBG_ERR_AUDIO(X) 		NEXUS_SHIM_ERR(X)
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
	eAudioDecoderTypeDecode		=	0,
	eAudioDecoderTypePassThru	=	1,
	eAudioDecoderTypeMax
} eAudioDecoderType;

typedef enum eAudioDecoderState
{
	eAudioDecoderStateStopped		=	0,
	eAudioDecoderStateStopPending	=	1,
	eAudioDecoderStateStartPending	=	2,
	eAudioDecoderStateStarted		=	3,

} eAudioDecoderState;

#define cStatusCheckTimerMs         250
#define cAstmCheckTimerMs           100
#define UINTY_GAIN_ZERO 			0
#define VIDEO_CHECK_TIMER_MS        250
#define MAX_WAIT_FOR_VIDEO_START    (2000 / VIDEO_CHECK_TIMER_MS)
#define cAudioPlaybackParserBand	0
#define cAudioPlaybackFakePid       (0xC0)
#define MAX_AUDIO_READ 				(188*1024)

#define mMapNexuxMpegLayer(x)	(x == NEXUS_AudioMpegLayer_e1) ? 1 : \
								(x == NEXUS_AudioMpegLayer_e2) ? 2 : \
								(x == NEXUS_AudioMpegLayer_e3) ? 3 : -1

#define mMapNexusMpegMode(x)	(x == NEXUS_AudioMpegChannelMode_eStereo) ? STEREO_MODE : \
								(x == NEXUS_AudioMpegChannelMode_eIntensityStereo) ? JOINT_STEREO_MODE : \
								(x == NEXUS_AudioMpegChannelMode_eDualChannel) ? DUAL_CHANNEL_MODE : \
								(x == NEXUS_AudioMpegChannelMode_eSingleChannel) ? SINGLE_CHANNEL_MODE : -1

#define mMapNexusMpegSampleRate(x) (x == 48000) ? SAMPLING_48 : \
								   (x == 44100) ? SAMPLING_44_1 : \
								   (x == 32000)	? SAMPLING_32 : -1

#define mMapHDIAC3Downmix(x) 	(x == SURROUND_STEREO) ? NEXUS_AudioDecoderDolbyStereoDownmixMode_eDolbySurroundCompatible : \
								(x == CONVENTIONAL_STEREO) ? NEXUS_AudioDecoderDolbyStereoDownmixMode_eStandard : -1

#define mMapHDIAudioRouting(x) 	(x == AUDIO_NORMAL) ? NEXUS_AudioDecoderDualMonoMode_eStereo : \
								(x == AUDIO_LEFT) ? NEXUS_AudioDecoderDualMonoMode_eLeft : \
								(x == AUDIO_RIGHT) ? NEXUS_AudioDecoderDualMonoMode_eRight : \
							    (x == AUDIO_MONO) ? NEXUS_AudioDecoderDualMonoMode_eMix : -1

#define HDI_STATE_CHANGE        			0x0001
#define HDI_AUDIO_CODING_STANDARD_CHANGE	0x0002
#define HDI_AUDIO_DECODING_PARMS_CHANGE		0x0004
#define cCdbFullnessThreshold				5
#define NUM_AUDIO_DECODERS      			1

/****************************************************************************
    STRUCTURE DEFINITIONS
****************************************************************************/

/* Holds driver states */
typedef struct tAudioDriver
{
	BKNI_MutexHandle        hAudioMutex;
	DIGITAL_AUDIO_SOURCES   CurrentSpdifMode;
	AUDIO_STATUS            CurrentAudioStatus;
	XCONNECTION             Xconn;
	bool                    DecoderEnabled;
	BKNI_EventHandle        gAudioLockUnlockEvent;
	NTIMER_TimerHandle      hTimer;
	eAudioDecoderState      AudioDecoderState[eAudioDecoderTypeMax];
	AUDIO_STATE             LastReportedState;
	const AudioConfig 		*pAudioConfig;
	NTIMER_TimerHandle      hAstmTimer;
	BOOLEAN                 bAudioMute;
	OPERATING_MODES         operatingMode;
	/*To check if Live audio is started or not*/
	bool 	bLiveAudioStarted[eAudioDecoderTypeMax];
	bool	bIsStarted;
    ULONG                   videoStartCount;
    BOOLEAN                 videoRunning;
    NTIMER_TimerHandle      hVideoStartTimer;
	HDI_PL_AUDIO_STATUS_CHANGED_XT 	AudioStatus;
	BOOLEAN					bHasHdmiOutput;
	BOOLEAN					bHasSpdifOutput;
} tAudioDriver;

/* Hold things that we set in Nexus or handles that are returned from nexus */
typedef struct tAudioNexus
{
	NEXUS_PidChannelHandle          hMpegPlaybackPidChannel;
	NEXUS_SimpleAudioDecoderHandle	hAudioDecoder[eAudioDecoderTypeMax];
	NEXUS_SimpleAudioPlaybackHandle	hAudioPlayback;
	NEXUS_SimpleAudioDecoderStartSettings DecoderStartSettings;

	NEXUS_PidChannelHandle          hAudioPidChannel;
	NEXUS_PlatformConfiguration     PlatformConfig;
	NEXUS_PlaypumpHandle            hMpegAudioPlayback;

	NEXUS_AudioOutput               audioDacOutput;
	NEXUS_AudioOutput               audioSpdifOutput;
	NEXUS_AudioOutput		  		audioHdmiOutput;

	NEXUS_AudioInput                audioDecodeStereoInput;
	NEXUS_AudioInput                audioPassthruStereoInput;
	NEXUS_AudioInput                audioPassthruCompInput;
	NEXUS_AudioInput                audioPlaybackInput;
} tAudioNexus;

/* Holds variables used during sound playback */
typedef struct tSoundFilePlay
{
	DEVICE_NO                       Decoder;
	int8_t                          *pBuffer;
	uint32_t                        NumBytes;
	AUDIO_TYPE                      Type;

	HDI_PL_AUDIO_FILE_COMPLETED_XT  PlaybackDone;
	eAudioDecoderState              State;
	NEXUS_ThreadHandle              hAudioPlaybackTask;
	BKNI_EventHandle                gAudioPlaybackEvent;
	BKNI_EventHandle                hPlaybackEvent;

} tSoundFilePlay;


/****************************************************************************
    Global Variables
****************************************************************************/
static tAudioNexus          gAudioNexus;
static tAudioDriver         gAudioDriver;
static tSoundFilePlay       gSoundFilePlay;
static DOLBY_OP_MODE        gDolbyOpMode;
static AC3_DYN_RANGE        gAc3DynRange;

DEVICE_NO g_decoder;

/****************************************************************************
    Static Function Prototypes
****************************************************************************/

static void AUDIO_P_PlaybackDataReadyCB(void *pParam1, int param2);
static HDI_STATUS AUDIO_P_PlayMpegSoundFile(	DEVICE_NO decoder,
												AUDIO_TYPE audio_type,
												UBYTE *audio_sample,
												ULONG number_of_bytes,
												HDI_PL_AUDIO_FILE_COMPLETED_XT *pEvent);
static HDI_STATUS AUDIO_P_GetXconnection(DEVICE_NO decoder, XCONNECTION *pXconn);
static bool AUDIO_P_EnabledAVDevice(DEVICE_NO decoder);
static HDI_STATUS AUDIO_P_IsValidAVDevice(DEVICE_NO decoder);
static HDI_STATUS AUDIO_P_SetAudioMute (BOOLEAN mute);


/****************************************************************************
	Callback from the demux when audio configuration changes in the demux
	(like a different audio pid).
****************************************************************************/

static void AUDIO_P_DemuxChanged_Callback(void *context, int param)
{
    DEMUX_DemuxStatus	demuxStatus;
	NEXUS_Error			ErrorCode;
	XCONNECTION 		Xconn;
	HDI_STATUS			RetCode;

	RetCode = AUDIO_P_GetXconnection(0, &Xconn);

	if (RetCode != OK)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_XCONNECTION"));
		return;
	}

	/* Demux says that something changed. */
	/* Grab the new state */
    if (DEMUX_GetDemuxStatus(Xconn, &demuxStatus) != OK)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error getting the Demux state."));
		return;
	}
	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	/* Stop the audio decoder */
	if (gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] == eAudioDecoderStateStarted)
	{
		NEXUS_AudioDecoder_Stop(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode]);
		gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStartPending;
		gAudioDriver.bLiveAudioStarted[eAudioDecoderTypeDecode] = false;
	}

	if (gAudioNexus.hAudioDecoder[eAudioDecoderTypePassThru]&&
		gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru] == eAudioDecoderStateStarted)
	{
		NEXUS_AudioDecoder_Stop(gAudioNexus.hAudioDecoder[eAudioDecoderTypePassThru]);
		gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru] = eAudioDecoderStateStartPending;
		gAudioDriver.bLiveAudioStarted[eAudioDecoderTypePassThru] = false;
	}

	/*Post Unlock to NDS core*/
	if(gAudioDriver.AudioStatus.audio_state.state == AUDIO_RUNNING)
	{
		gAudioDriver.AudioStatus.audio_state.state	= AUDIO_STOPPED;
		gAudioDriver.AudioStatus.change_mask 		= HDI_STATE_CHANGE;
		gAudioDriver.AudioStatus.xconnection 		= Xconn;

		OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT,
					  &gAudioDriver.AudioStatus,
					  sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

		gAudioDriver.LastReportedState = AUDIO_STOPPED;

		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "New STATE: %s", "AUDIO_STOPPED"));
	}

	/* Save PID channel local copy */
	gAudioNexus.hAudioPidChannel = demuxStatus.audioPidChannel;

	NEXUS_SimpleAudioDecoder_GetDefaultStartSettings(&gAudioNexus.DecoderStartSettings);

	gAudioNexus.DecoderStartSettings.primary.pidChannel = demuxStatus.audioPidChannel;
	gAudioNexus.DecoderStartSettings.primary.codec 		= demuxStatus.audioCodec;
	gAudioNexus.DecoderStartSettings.primary.stcChannel	= demuxStatus.stcChannel;

	if (gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] == eAudioDecoderStateStartPending)
	{
		DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Started the decoder "));
		ErrorCode = NEXUS_SimpleAudioDecoder_Start( gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
													&gAudioNexus.DecoderStartSettings);

		if (ErrorCode != NEXUS_SUCCESS)
		{
			DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error restarting audio decoder "));
		}
		else
		{
			gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStarted;
			gAudioDriver.bLiveAudioStarted[eAudioDecoderTypeDecode] = true;
		}
	}

	if (gAudioNexus.hAudioDecoder[eAudioDecoderTypePassThru]&&
		gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru] == eAudioDecoderStateStartPending)
	{
		ErrorCode = NEXUS_SimpleAudioDecoder_Start( gAudioNexus.hAudioDecoder[eAudioDecoderTypePassThru],
													&gAudioNexus.DecoderStartSettings);

		if (ErrorCode != NEXUS_SUCCESS)
		{
			DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error restarting audio decoder "));
		}
		else
		{
			gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru] = eAudioDecoderStateStarted;
			gAudioDriver.bLiveAudioStarted[eAudioDecoderTypePassThru] = true;
		}
	}
	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
}


/****************************************************************************
	Timer callback to check and audio decoder status if needed.
****************************************************************************/
static void AUDIO_P_LockUnlockCheck_Timer(void *context, int param)
{
	static ULONG	LastCdbDepth 		= 0;
	static USHORT	CdbStoppedCount 	= 0;
	static USHORT	CdbStartedCount		= 0;
	static bool 	IsDecoderRunning	= false;
	NEXUS_Error 	ret_val				= 0;

	XCONNECTION Xconn;
	NEXUS_AudioDecoderStatus		DecoderStatus;
	HDI_PL_AUDIO_STATUS_CHANGED_XT 	AudioStatus;
	#ifdef BDBG_DEBUG_BUILD
	const char * asAudioState[] = {"AUDIO_RUNNING", "AUDIO_STOPPED", "AUDIO_ERROR"};
	#endif

	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	BKNI_Memset(&AudioStatus, 0x0, sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

	AudioStatus 			= gAudioDriver.AudioStatus;
	AudioStatus.change_mask = 0;

	if( BERR_SUCCESS == BKNI_WaitForEvent(gAudioDriver.gAudioLockUnlockEvent, 1) )
	{
		/* We got a lock */
		ret_val = NEXUS_SimpleAudioDecoder_GetStatus(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],&DecoderStatus);

		switch(DecoderStatus.codec)
		{
			case NEXUS_AudioCodec_eMpeg:
			{
				AudioStatus.audio_state.standard_id                                 = MPEG;
				AudioStatus.audio_state.parameters.mpeg_status.layer 				= mMapNexuxMpegLayer(DecoderStatus.codecStatus.mpeg.layer);
				AudioStatus.audio_state.parameters.mpeg_status.mode					= mMapNexusMpegMode(DecoderStatus.codecStatus.mpeg.channelMode);
				AudioStatus.audio_state.parameters.mpeg_status.sampling_frequency	= mMapNexusMpegSampleRate(DecoderStatus.sampleRate);

				DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "standard_id = %d, mpeg layer = %d, mpeg mode = %d, sampling rate = %d"
											,	AudioStatus.audio_state.standard_id
											,	AudioStatus.audio_state.parameters.mpeg_status.layer
											,	AudioStatus.audio_state.parameters.mpeg_status.mode
											,	AudioStatus.audio_state.parameters.mpeg_status.sampling_frequency));
			}
			break;

			case NEXUS_AudioCodec_eAac:
			case NEXUS_AudioCodec_eAacPlus/*NEXUS_AudioCodec_eAacPlusLoas*/:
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
			AudioStatus.change_mask = HDI_STATE_CHANGE |HDI_AUDIO_CODING_STANDARD_CHANGE |
									HDI_AUDIO_DECODING_PARMS_CHANGE;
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
				if(!BKNI_Memcmp(&gAudioDriver.AudioStatus.audio_state.parameters,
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

		AudioStatus.xconnection 		= Xconn;
		gAudioDriver.LastReportedState 	= AUDIO_RUNNING;

		OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT,
					  &AudioStatus,
					  sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

		IsDecoderRunning = true;
		DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "New STATE: %s", asAudioState[AudioStatus.audio_state.state]));

		CdbStoppedCount = 0;
		CdbStartedCount = 0;
		LastCdbDepth 	= 0;
	}
	else
	{
		/* Monitor audio CDB depth */
       	ret_val = NEXUS_SimpleAudioDecoder_GetStatus(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode], &DecoderStatus);

		//DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "ret_val %d, DecoderStatus.codec %d", ret_val, DecoderStatus.codec));

       	if (DecoderStatus.fifoDepth == LastCdbDepth)
		{
			CdbStoppedCount++;
			CdbStartedCount = 0;
		}
		else
		{
			LastCdbDepth = DecoderStatus.fifoDepth;
			CdbStoppedCount = 0;
			CdbStartedCount++;
		}

		/*
			This shoukld give us cCdbFullnessThreshold * cStatusCheckTimerMs
			(currently 1.25) milliseconds to declare if the CDB is
			stopped (AUDIO_STOPPED) / flowing (AUDIO_RUNNING)
		*/

		if ((IsDecoderRunning) && (CdbStoppedCount >= cCdbFullnessThreshold) &&
			(gAudioDriver.AudioStatus.audio_state.state ==  AUDIO_RUNNING))
		{
			/* Audio CDB stopped moving - declare decoder stopped */
			AudioStatus.audio_state.state 	= AUDIO_STOPPED;
			AudioStatus.change_mask 		= HDI_STATE_CHANGE;

			AUDIO_P_GetXconnection(0, &Xconn);

			AudioStatus.xconnection = Xconn;

			OSQPostToCore(	HDI_EV_AUDIO_STATUS_CHANGED_XT,
							&AudioStatus,
							sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

			gAudioDriver.LastReportedState = AUDIO_STOPPED;
			IsDecoderRunning	= false;
			CdbStoppedCount 	= 0;
			CdbStartedCount 	= 0;
			LastCdbDepth 		= 0;

			DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "New STATE: %s", asAudioState[AudioStatus.audio_state.state]));
		}

		if ((!IsDecoderRunning) && (CdbStartedCount >= cCdbFullnessThreshold) &&
			(gAudioDriver.AudioStatus.audio_state.state !=  AUDIO_RUNNING))
		{
			/*
			Data had stopped flowing to the decoder but now has been
			resumed. This most easily demonstrated by pausing and
			then restarting a stream from a stream player.
			*/
			switch(DecoderStatus.codec)
			{
				case NEXUS_AudioCodec_eMpeg:
				{
					AudioStatus.audio_state.standard_id = MPEG;
					AudioStatus.audio_state.parameters.mpeg_status.layer = 	mMapNexuxMpegLayer(
																		DecoderStatus.codecStatus.mpeg.layer);
					AudioStatus.audio_state.parameters.mpeg_status.mode = mMapNexusMpegMode(
																		DecoderStatus.codecStatus.mpeg.channelMode);
					AudioStatus.audio_state.parameters.mpeg_status.sampling_frequency =
						mMapNexusMpegSampleRate(DecoderStatus.sampleRate);
					DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "standard_id = %d, mpeg layer = %d, mpeg mode = %d, sampling rate = %d",
								AudioStatus.audio_state.standard_id, AudioStatus.audio_state.parameters.mpeg_status.layer,
								AudioStatus.audio_state.parameters.mpeg_status.mode, AudioStatus.audio_state.parameters.mpeg_status.sampling_frequency));
				}
				break;
				case NEXUS_AudioCodec_eAacLoas:
				case NEXUS_AudioCodec_eAac:
				case NEXUS_AudioCodec_eAacPlus/*NEXUS_AudioCodec_eAacPlusLoas*/:
				case NEXUS_AudioCodec_eAacPlusAdts:
				{
					/*Nothing for this because there is no union for AAC*/
				}
				break;

				case NEXUS_AudioCodec_eAc3:
	   			case NEXUS_AudioCodec_eAc3Plus:
				{
					/*To do when AC3 will be supported*/
				}
				break;

				default:
					DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unknown codec %d", DecoderStatus.codec));
				break;
			}

			AudioStatus.audio_state.state = AUDIO_RUNNING;

			/*Audio Unlock -> Audio lock: Fill all payloads as possible*/
			AudioStatus.change_mask = HDI_STATE_CHANGE |HDI_AUDIO_CODING_STANDARD_CHANGE |
									HDI_AUDIO_DECODING_PARMS_CHANGE;

			AUDIO_P_GetXconnection(0, &Xconn);
			AudioStatus.xconnection 		= Xconn;
			gAudioDriver.LastReportedState	= AUDIO_RUNNING;

			OSQPostToCore(	HDI_EV_AUDIO_STATUS_CHANGED_XT,
							&AudioStatus,
							sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

			IsDecoderRunning = true;
			DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "New STATE: %s", asAudioState[AudioStatus.audio_state.state]));

			CdbStoppedCount = 0;
			CdbStartedCount = 0;
			LastCdbDepth 	= 0;
		}
	}
	/*Save audioStatus*/
	gAudioDriver.AudioStatus = AudioStatus;

   	/* Restart our timer so we can check audio status again */
    gAudioDriver.hTimer = NTIMER_ScheduleTimer( cStatusCheckTimerMs,
												AUDIO_P_LockUnlockCheck_Timer,
												NULL,
												0);

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
}


/****************************************************************************
	Timer callback to start ASTM.
****************************************************************************/
static void AUDIO_P_Astm_Timer(void *context, int param)
{
    DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "AUDIO_P_Astm_Timer"));

    /* Start ASTM */
    //BCMASTM_Start(BCMAstm_DecoderControl_Audio);
}

/****************************************************************************
****************************************************************************/
static void AUDIO_P_VideoStart_Timer(void * context, int param)
{
    tAudioDriver * pAudio = (tAudioDriver *)context;

    if (pAudio == NULL)
	{
        return;
    }

    BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

    pAudio->hVideoStartTimer = NULL;

    if (pAudio->videoStartCount >= MAX_WAIT_FOR_VIDEO_START)
	{
        /* Timed out waiting for video to start. It doesn't matter if it's started
           now or not, we're going to unmute audio if necessary
        */
		/*We will set ASTM as audio master mode*/
		//BCMASTM_Start(BCMAstm_DecoderControl_Audio);
        AUDIO_P_SetAudioMute(gAudioDriver.bAudioMute);
        goto noErrComplete;
    }

    if (pAudio->videoRunning)
	{
        /* Video is running. Go ahead an unmute audio */
        AUDIO_P_SetAudioMute(gAudioDriver.bAudioMute);
        goto noErrComplete;
    }

    /* Video not running yet. Reload our timer */
    pAudio->videoStartCount++;
    pAudio->hVideoStartTimer = NTIMER_ScheduleTimer(VIDEO_CHECK_TIMER_MS,
													AUDIO_P_VideoStart_Timer,
													pAudio,
													0);

noErrComplete:
    BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
}

/****************************************************************************
	Audio driver initializer
****************************************************************************/
HDI_STATUS AUDIO_Init(void)
{
	int	                            Count;
	NEXUS_Error 	                ret_val = 0;
	BERR_Code                       rc      = BERR_SUCCESS;
	NEXUS_ThreadSettings			ThreadSettings;
	unsigned int					playbackTaskPriority;
	const BSPCFG_VideoConfig 		*pVideoConfig;
	NEXUS_AudioDecoderCodecSettings AudioDecoderCodecSettings;

	gAudioNexus.hAudioDecoder[0] = g_BspCfgHandles.hAudioDecoder[0];
	gAudioNexus.hAudioDecoder[1] = g_BspCfgHandles.hAudioDecoder[1];

	NEXUS_SimpleAudioDecoder_GetCodecSettings(	gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
												NEXUS_SimpleAudioDecoderSelector_ePrimary,
												NEXUS_AudioCodec_eAacPlus,
												&AudioDecoderCodecSettings);

	AudioDecoderCodecSettings.codec 								= NEXUS_AudioCodec_eAacPlus;
	AudioDecoderCodecSettings.codecSettings.aacPlus.drcMode 		= NEXUS_AudioDecoderDolbyPulseDrcMode_eRf;
	AudioDecoderCodecSettings.codecSettings.aacPlus.drcTargetLevel	= AUDIO_AAC_DRC_TARGET_LEVEL;

	NEXUS_SimpleAudioDecoder_SetCodecSettings(	gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
												NEXUS_SimpleAudioDecoderSelector_ePrimary,
												&AudioDecoderCodecSettings);

	NEXUS_SimpleAudioDecoder_GetCodecSettings(	gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
												NEXUS_SimpleAudioDecoderSelector_ePrimary,
												NEXUS_AudioCodec_eAac,
												&AudioDecoderCodecSettings);

	AudioDecoderCodecSettings.codec 							= NEXUS_AudioCodec_eAac;
	AudioDecoderCodecSettings.codecSettings.aac.drcMode 		= NEXUS_AudioDecoderDolbyPulseDrcMode_eRf;
	AudioDecoderCodecSettings.codecSettings.aac.drcTargetLevel	= AUDIO_AAC_DRC_TARGET_LEVEL;

	NEXUS_SimpleAudioDecoder_SetCodecSettings(	gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
												NEXUS_SimpleAudioDecoderSelector_ePrimary,
												&AudioDecoderCodecSettings);
    gAudioDriver.bHasHdmiOutput     = true;
    gAudioDriver.bHasSpdifOutput    = true;

	/* Set start state to false */
	for (Count = 0; Count < eAudioDecoderTypeMax; Count++)
	{
		gAudioDriver.AudioDecoderState[Count] = eAudioDecoderStateStopped;
		gAudioDriver.bLiveAudioStarted[Count] = false;
	}

	/* Get our audio level capabilities */
	GetAudioConfig(&(gAudioDriver.pAudioConfig));

	/*HDI revision21 says that audio leve should be UINTY_GAIN_ZERO and muted. It is same to STANDBY_MODE*/
	{
        NxClient_AudioSettings		OutputSettings;
		NEXUS_AudioOutputSettings	OOutputSettings;
		BYTE 	                    left_level,
		                            right_level;
		int 	                    leftadj,
		                            rightadj;

		left_level = right_level = UINTY_GAIN_ZERO - MIN_AUDIO_LEVEL;

		if(gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType == NEXUS_AudioVolumeType_eDecibel)
		{
			leftadj 	= gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[left_level];
			rightadj	= gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[right_level];
		}
		else
		{
			leftadj		= left_level*(NEXUS_AUDIO_VOLUME_LINEAR_NORMAL- NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
			rightadj	= right_level*(NEXUS_AUDIO_VOLUME_LINEAR_NORMAL- NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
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
	CORESetAudioLimits(	gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel,
						gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel,
						gAudioDriver.pAudioConfig->AudioLevels.balanceControl);


	/* Create event for audio decoder lock  */
	if((rc = BKNI_CreateEvent(&gAudioDriver.gAudioLockUnlockEvent)) != BERR_SUCCESS)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Could not create gAudioLockUnlockEvent Handle"));
		return NOT_OK;
	}

	BKNI_ResetEvent(gAudioDriver.gAudioLockUnlockEvent);

	gAudioDriver.LastReportedState				= AUDIO_STOPPED;
	gAudioDriver.AudioStatus.audio_state.state	= AUDIO_STOPPED;

	/* Create audio driver mutex */
	rc = BKNI_CreateMutex(&gAudioDriver.hAudioMutex);

	if (rc != BERR_SUCCESS)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Unable to create AudioMutex"));
		return NOT_OK;;
	}

	/* Register callback to demux for audio PID changes */
   	/* Tell the demux object to inform us anytime something changes */
    DEMUX_RegisterAudioCallback((DEMUX_Callback) AUDIO_P_DemuxChanged_Callback, NULL, 0);

    /* Start our flow timer so we can check video status */
    gAudioDriver.hTimer = NTIMER_ScheduleTimer(cStatusCheckTimerMs, AUDIO_P_LockUnlockCheck_Timer, NULL, 0);

	return OK;
}


/****************************************************************************
	Callback from the audio decoder.
****************************************************************************/
static void AUDIO_P_SourceChangedCallback(void *pParam1, int param2)
{
	BKNI_SetEvent(gAudioDriver.gAudioLockUnlockEvent);
}

extern OS_EVENT *driver_sync_sem;

/****************************************************************************
	Mute the audio outputs.
****************************************************************************/
static HDI_STATUS AUDIO_P_SetAudioMute (BOOLEAN mute)
{
	NxClient_AudioSettings		OutputSettings;
	NEXUS_Error					ErrorCode;
	HDI_STATUS					RetCode = OK;

	if((mute != TRUE) && (mute != FALSE))
	{
		return PARAMETER_ERROR;
	}

	NxClient_GetAudioSettings(&OutputSettings);

	DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Set Audio mute GetSettings M[%d] LV[%d] RV[%d]"
											,	OutputSettings.muted
											,	OutputSettings.leftVolume
											,	OutputSettings.rightVolume ));
	if (mute)
	{
		OutputSettings.muted        = true;
		OutputSettings.dac.muted	= true;
	}
	else
	{
		OutputSettings.muted        = false;
		OutputSettings.dac.muted	= false;
	}

	if(gAudioDriver.bHasHdmiOutput)
	{
		NxClient_GetAudioSettings(&OutputSettings);

		if (mute)
		{
			OutputSettings.muted        = true;
			OutputSettings.hdmi.muted	= true;
		}
		else
		{
			OutputSettings.muted        = false;
			OutputSettings.hdmi.muted	= false;
		}
	}

	if(gAudioDriver.bHasSpdifOutput)
	{
		if (mute)
		{
			OutputSettings.muted        = true;
			OutputSettings.spdif.muted	= true;
		}
		else
		{
			OutputSettings.muted        = false;
			OutputSettings.spdif.muted	= false;
		}
    }

    ErrorCode = NxClient_SetAudioSettings(&OutputSettings);

    if (ErrorCode != NEXUS_SUCCESS)
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error setting mute"));
    }

	if (ErrorCode == NEXUS_SUCCESS)
	{
		RetCode	= OK;
	}
	else
	{
		RetCode	= NOT_OK;
	}

	return RetCode;
}

/****************************************************************************
	Callback when playback buffer has space for the next audio sample.
****************************************************************************/
static void AUDIO_P_PlaybackDataReadyCB(void *pParam1, int param2)
{
    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "callback - channel 0x%08x", (unsigned)pParam1));

    pParam1 = pParam1;    /*unused*/
    BKNI_SetEvent((BKNI_EventHandle)param2);
}


/****************************************************************************
	Play and mpeg1 or mpeg2 PES file.
****************************************************************************/
static HDI_STATUS AUDIO_P_PlayMpegSoundFile(DEVICE_NO decoder,
											AUDIO_TYPE audio_type,
											UBYTE *audio_sample,
											ULONG number_of_bytes,
											HDI_PL_AUDIO_FILE_COMPLETED_XT  *pEvent)
{
  	size_t 		BytesToPlay;
    size_t 		BytesPlayed;
    size_t 		Offset;
    void 		*pBuffer;
    size_t 		BufferSize;
	NEXUS_Error	ErrorCode;
   	HDI_STATUS	RetCode;

   	unsigned 	Pos;
    unsigned 	LastDepth;
    ULONG		LastDepthTime;
	ULONG 		CurrentDepthTime;
    NEXUS_PlaypumpStatus 		PlaypumpStatus;
    NEXUS_AudioDecoderStatus 	AudioDecoderStatus;
	uint16_t					Count;
	eAudioDecoderState			DecoderState;
	bool						KeepGoing;
	NEXUS_AudioDecoderStartSettings	DecoderPlaybackSettings;

	Pos 			= 0;
	LastDepth 		= 0;
	LastDepthTime	= CurrentDepthTime = 0;
	RetCode 		= OK;

	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	/*Stop audio ASTM*/
	//BCMASTM_Stop(BCMAstm_DecoderControl_Audio);

	/* Stop the main and pass thru decoders */
	if (gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] == eAudioDecoderStateStarted)
	{
		NEXUS_AudioDecoder_Stop(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode]);
		gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStartPending;
	}

	if (gAudioNexus.hAudioDecoder[eAudioDecoderTypePassThru]&&
		gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru] == eAudioDecoderStateStarted)
	{
		NEXUS_AudioDecoder_Stop(gAudioNexus.hAudioDecoder[eAudioDecoderTypePassThru]);
		gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru] = eAudioDecoderStateStartPending;
	}
	/*Post Unlock to NDS core*/
	if(gAudioDriver.AudioStatus.audio_state.state == AUDIO_RUNNING)
	{
		XCONNECTION Xconn;

		gAudioDriver.AudioStatus.audio_state.state 	= AUDIO_STOPPED;
		gAudioDriver.AudioStatus.change_mask 		= HDI_STATE_CHANGE;

		AUDIO_P_GetXconnection(0, &Xconn);

		gAudioDriver.AudioStatus.xconnection = Xconn;

		OSQPostToCore(	HDI_EV_AUDIO_STATUS_CHANGED_XT,
						&gAudioDriver.AudioStatus,
						sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

		gAudioDriver.LastReportedState = AUDIO_STOPPED;

		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "New STATE: %s", "AUDIO_STOPPED"));
	}

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
    NEXUS_Playpump_Start(gAudioNexus.hMpegAudioPlayback);

	/* Start the mpeg audio playback decoder */
	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	NEXUS_AudioDecoder_GetDefaultStartSettings(&DecoderPlaybackSettings);
	DecoderPlaybackSettings.pidChannel 	= gAudioNexus.hMpegPlaybackPidChannel;
	DecoderPlaybackSettings.codec 		= NEXUS_AudioCodec_eMpeg;

	ErrorCode = NEXUS_AudioDecoder_Start(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
										&DecoderPlaybackSettings);

	if (ErrorCode == NEXUS_SUCCESS)
	{
		gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStarted;
	}
	else
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting the audio playback decoder."));
	}

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	BytesToPlay = number_of_bytes;
	BytesPlayed = 0;
	Offset 		= 0;

	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	gSoundFilePlay.State 	= eAudioDecoderStateStarted;
	DecoderState 			= eAudioDecoderStateStarted;

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	KeepGoing = true;

    while (KeepGoing)
	{
        /*void *buffer;
        size_t buffer_size;
        NEXUS_Error rc;*/

        if (NEXUS_Playpump_GetBuffer(gAudioNexus.hMpegAudioPlayback, &pBuffer, &BufferSize))
        {
        	break;
        }

		if (BufferSize == 0)
		{
            BKNI_WaitForEvent(gSoundFilePlay.hPlaybackEvent, BKNI_INFINITE);
            continue;
        }

        /* The first call to get_buffer will return the entire XPT playback buffer.
        If we use it, we're going to have to wait until the descriptor is complete,
        and then we're going to underflow. So use a max size. */
        if (BufferSize > MAX_AUDIO_READ)
        {
        	BufferSize = MAX_AUDIO_READ;
		}

		if (BufferSize > (number_of_bytes - Pos))
        {
        	BufferSize = number_of_bytes - Pos;
		}

        BKNI_Memcpy(pBuffer, &audio_sample[Pos], BufferSize);

        //RetCode = NEXUS_Playpump_ReadComplete(gAudioNexus.hMpegAudioPlayback, 0, BufferSize);

        Pos += BufferSize;

		if (Pos == number_of_bytes)
		{
            KeepGoing = false; /* only play once */
        }

		BKNI_AcquireMutex(gAudioDriver.hAudioMutex);
		DecoderState = gSoundFilePlay.State;
		BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

		if ((DecoderState == eAudioDecoderStateStopPending) ||
			(DecoderState == eAudioDecoderStateStartPending))
		{
			KeepGoing = false;
		}
    }

	if ((DecoderState != eAudioDecoderStateStopPending) &&
		(DecoderState != eAudioDecoderStateStartPending))
	{
		KeepGoing = true;

    	/* wait for the end of decode or stop play */

    	/* first, wait for the playback fifo to go to zero. */
    	while (KeepGoing )
		{
        	NEXUS_Playpump_GetStatus(gAudioNexus.hMpegAudioPlayback, &PlaypumpStatus);

			if (PlaypumpStatus.fifoDepth == 0)
            {
            	break;
			}

			BKNI_AcquireMutex(gAudioDriver.hAudioMutex);
			DecoderState = gSoundFilePlay.State;
			BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

			if ((DecoderState == eAudioDecoderStateStopPending) ||
				(DecoderState == eAudioDecoderStateStartPending))
				KeepGoing = false;
			else
        		BKNI_Sleep(200);
    	}

    	/* second, wait for the audio fifo to stay static for a period of time. */
		Count 		= 0;
		KeepGoing 	= true;

    	while (KeepGoing)
		{
        	NEXUS_AudioDecoder_GetStatus(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode], &AudioDecoderStatus);

        	if (AudioDecoderStatus.fifoDepth == LastDepth)
			{
            	if (Count > 5) /* Means CDB was stuck for 50 * 50 = 250 ms */
				{
                	/* if the audio CDB is static for 1/4 second, then we're done */
					DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Audio CDB stopped moving"));
                	KeepGoing = false;
            	}
        	}
        	else
			{
            	LastDepth 	= AudioDecoderStatus.fifoDepth;
            	Count 		= 0;

        		BKNI_Sleep(50);

				BKNI_AcquireMutex(gAudioDriver.hAudioMutex);
				DecoderState = gSoundFilePlay.State;
				BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

				if ((DecoderState == eAudioDecoderStateStopPending) ||
					(DecoderState == eAudioDecoderStateStartPending))
					KeepGoing = false;
				else
        			BKNI_Sleep(50);

			}
			Count++;
    	}
	}

	/* Decode is done */
    NEXUS_Playpump_Stop(gAudioNexus.hMpegAudioPlayback);

	/* Stop the audio decoder */
	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);
	NEXUS_AudioDecoder_Stop(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode]);
	gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStartPending;
	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	/* File played back fully */
	if (1 /*DecoderState != eAudioDecoderStateStopPending*/)
	{
		DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Sending HDI_EV_AUDIO_FILE_COMPLETED_XT with event qualifier = %d",
				  pEvent->event_qualifier));
		OSQPostToCore(HDI_EV_AUDIO_FILE_COMPLETED_XT, pEvent,
			sizeof(HDI_PL_AUDIO_FILE_COMPLETED_XT));
	}

	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);
	gSoundFilePlay.State = eAudioDecoderStateStopped;
	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	/* To avoid Assertion when STC channel is closed*/
	{
		DEMUX_DemuxStatus 	demuxStatus;
		XCONNECTION 		Xconn;

		RetCode = AUDIO_P_GetXconnection(0, &Xconn);

		if (RetCode != OK)
		{
			return RetCode;

		}
		if (DEMUX_GetDemuxStatus(Xconn, &demuxStatus) != OK)
		{
			DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error getting the Demux state."));
			return RetCode;
		}

		BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

		NEXUS_SimpleAudioDecoder_GetDefaultStartSettings(&gAudioNexus.DecoderStartSettings);

		gAudioNexus.DecoderStartSettings.primary.pidChannel = demuxStatus.audioPidChannel;
		gAudioNexus.DecoderStartSettings.primary.codec		= demuxStatus.audioCodec;
		gAudioNexus.DecoderStartSettings.primary.stcChannel = demuxStatus.stcChannel;
	}

	/* Restart the decoders as required */
	if (gAudioDriver.bLiveAudioStarted[eAudioDecoderTypeDecode] == true)
	{
		ErrorCode = NEXUS_AudioDecoder_Start(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
											&gAudioNexus.DecoderStartSettings);

		if (ErrorCode != NEXUS_SUCCESS)
		{
			DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting the main decoder."));
		}
		else
		{
			gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStarted;
		}
	}
	if (gAudioNexus.hAudioDecoder[eAudioDecoderTypePassThru]&&
		gAudioDriver.bLiveAudioStarted[eAudioDecoderTypePassThru] == true)
	{
		ErrorCode = NEXUS_AudioDecoder_Start(gAudioNexus.hAudioDecoder[eAudioDecoderTypePassThru],
											&gAudioNexus.DecoderStartSettings);

		if (ErrorCode != NEXUS_SUCCESS)
		{
			DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting the pass-thru decoder."));
		}
		else
		{
			gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru] = eAudioDecoderStateStarted;
		}
	}
	/* ASTM start */
	if(gAudioDriver.bLiveAudioStarted[eAudioDecoderTypeDecode] == true)
	{
		//BCMASTM_Start(BCMAstm_DecoderControl_Audio);
	}
	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	return RetCode;
}


/****************************************************************************
	Set the audio operating mode.
****************************************************************************/
HDI_STATUS	AUDIO_SetOperatingMode(OPERATING_MODES mode)
{
    HDI_STATUS hdiStatus = OK;

    BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

    if (gAudioDriver.operatingMode == mode)
	{
        /* No state change - nothing to do */
        goto noErrComplete;
    }

    switch (mode)
    {
	    case NORMAL_MODE:
		{
	        /* Unmute audio only if mute wasn't previously set by the application */
	        if (gAudioDriver.bAudioMute == FALSE)
			{
	            AUDIO_P_SetAudioMute(false);
	        }
	    }
	    break;

	    case STANDBY_MODE:
		{
			/* Mute the audio if it isn't already, but don't change the mute state */
	        if (gAudioDriver.bAudioMute == FALSE) {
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
    BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

    return hdiStatus;
}


/****************************************************************************
    Disable the audio decoder. Called from hdidemux.c
****************************************************************************/
HDI_STATUS	AUDIO_DisableDecoder(DEVICE_NO decoder)
{
    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "[%ld]", decoder));
	gAudioDriver.DecoderEnabled = false;

	return OK;
}

/****************************************************************************
    Enable the audio decoder. Called from hdidemux.c
****************************************************************************/
HDI_STATUS	AUDIO_EnableDecoder(XCONNECTION xconn, DEVICE_NO decoder)
{
    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "decoder %ld : xconn %d", decoder, xconn));
	gAudioDriver.Xconn 			= xconn;
	gAudioDriver.DecoderEnabled = true;

	return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS	AUDIO_VideoIsRunning(BOOLEAN bRunning)
{
    BKNI_AcquireMutex(gAudioDriver.hAudioMutex);
    gAudioDriver.videoRunning = bRunning;
    BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
    return OK;
}

/****************************************************************************
****************************************************************************/
bool	AUDIO_IsDecoderStarted(void)
{
	return gAudioDriver.bIsStarted;
}

/******************************************************************************
******************************************************************************/
HDI_STATUS	AUDIO_GenerateTone(UBYTE duration)
{
	HDI_STATUS	hdiStatus = OK;
	int  		iTestToneDuration=0;

#ifndef PCM_PLAYBACK_SUPPORT
	return FEATURE_NOT_SUPPORTED;
#endif //PCM_PLAYBACK_SUPPORT

	/* This API need not be Re-entrant as per the spec */
	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Duration[%d]ms", duration));

	iTestToneDuration = duration*10;

	hdiStatus = AUDIO_P_PlayPCMSoundFile (	0,
											(UBYTE *)OneKhzTonePcmData,
											ONE_KHZ_PCM_TONE_DATA_SIZE,
											iTestToneDuration);
	if ( hdiStatus != OK )
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error returned from AUDIO_P_PlayPCMSoundFile"));
	}

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	return hdiStatus;
}


/****************************************************************************
    Return the xconnection associated with the decoder
****************************************************************************/

static HDI_STATUS AUDIO_P_GetXconnection(DEVICE_NO decoder, XCONNECTION *pXconn)
{
	HDI_STATUS	RetCode;

	if (gAudioDriver.DecoderEnabled)
	{
		*pXconn = gAudioDriver.Xconn;
		RetCode = OK;
	}
	else
	{
		RetCode = NO_XCONNECTION;
		*pXconn = 0;
	}

	return RetCode;
}


/****************************************************************************
    Determine if the decoder is both valid, but it doesn't have to be enabled
****************************************************************************/
static HDI_STATUS AUDIO_P_IsValidAVDevice(DEVICE_NO decoder)
{
    if (decoder >= NUM_AUDIO_DECODERS)
	{
        return PARAMETER_ERROR;
    }

    return OK;
}

/****************************************************************************
	Return the state of the decoder
****************************************************************************/
static bool AUDIO_P_EnabledAVDevice(DEVICE_NO decoder)
{
	return gAudioDriver.DecoderEnabled;
}

/****************************************************************************

****************************************************************************/
HDI_STATUS HDIStartAudioXt (DEVICE_NO decoder)
{
	NEXUS_Error					        ErrorCode;
	HDI_STATUS					        RetCode;
	NEXUS_SimpleAudioDecoderSettings    DecoderSettings;
    DEMUX_DemuxStatus			        demuxStatus;
	XCONNECTION					        Xconn;

	if (!AUDIO_P_EnabledAVDevice(decoder))
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "No X connection "));
		return NO_XCONNECTION;
	}

	RetCode = AUDIO_P_GetXconnection(0, &Xconn);

	if (RetCode != OK)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, " Get X Connection "));
		return NO_XCONNECTION;
	}

	/* Get pid channel information from the demux */
	if(DEMUX_GetDemuxStatus(Xconn, &demuxStatus) != OK)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "StartAVDevice -  Get DemuxStatus Xcon[%lu] demux:AudCodec[%d] AudPidChnl[%#X] PcrPidchnl[%#X] Stc[%#X]"
																,	Xconn
																,	demuxStatus.audioCodec
																,	demuxStatus.audioPidChannel
																,	demuxStatus.pcrPidChannel
																,	demuxStatus.stcChannel ));
		return NO_PID;
	}

	if(demuxStatus.audioPidChannel == NULL)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "StartAVDevice - Ko:NULL AudioPIDChannel "));
		return NO_PID;
	}

	g_decoder 						= decoder;
	gAudioNexus.hAudioPidChannel	= demuxStatus.audioPidChannel;

	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	/* Set up the settings */
    NEXUS_SimpleAudioDecoder_GetSettings(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode], &DecoderSettings);

    DecoderSettings.primary.sourceChanged.callback = AUDIO_P_SourceChangedCallback;

    if(NEXUS_SUCCESS != (ErrorCode = NEXUS_SimpleAudioDecoder_SetSettings(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
                                                                            &DecoderSettings)))
    {
        DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "audioCodec %d, AudioDecoderState %d, pidChannel 0x%X",
                                    demuxStatus.audioCodec,
                                    gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode],
                                    gAudioNexus.DecoderStartSettings.primary.pidChannel));
    }

	NEXUS_SimpleAudioDecoder_GetDefaultStartSettings(&gAudioNexus.DecoderStartSettings);

	gAudioNexus.DecoderStartSettings.primary.pidChannel = demuxStatus.audioPidChannel;
	gAudioNexus.DecoderStartSettings.primary.codec 		= demuxStatus.audioCodec;
	gAudioNexus.DecoderStartSettings.primary.stcChannel	= demuxStatus.stcChannel;

	/* Start the decoder */
	if ((gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] == eAudioDecoderStateStopped) ||
		(gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] == eAudioDecoderStateStartPending))
	{
	    if(gAudioNexus.DecoderStartSettings.primary.pidChannel)
	    {
	    	ErrorCode = NEXUS_SimpleAudioDecoder_SetStcChannel(	gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
																gAudioNexus.DecoderStartSettings.primary.stcChannel);

	    	ErrorCode = NEXUS_SimpleAudioDecoder_Start(	gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
														&gAudioNexus.DecoderStartSettings);
	    }

		if (ErrorCode == NEXUS_SUCCESS)
		{
			gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStarted;
		}
		else
		{
			DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting the main Audio decoder."));
		}

		if (ErrorCode != NEXUS_SUCCESS)
		{
			DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting the Audio decoder."));
			RetCode = NOT_OK;
		}
		else
		{
			RetCode = OK;
		}
	}
	else
	{
		/* Nothing to do */
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv Audio Decoder State %d", gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode]));
		RetCode = OK;
	}

	if (demuxStatus.videoPidChannel == NULL)
	{
		/* It is likely that this a audio only decode. Set a timer so that
		video has time to start ASTM before we do. */
    	gAudioDriver.hAstmTimer = NTIMER_ScheduleTimer(cAstmCheckTimerMs, AUDIO_P_Astm_Timer, NULL, 0);
	}
	else
	{
	    /* We don't want audio to start before video. Since we don't believe this is
	       an audio-only decode, mute audio and start a timer to wait for video to
	       tell us that it has started. If it takes too long, we'll go ahead and
	       unmute audio
	    */
	    AUDIO_P_SetAudioMute(TRUE);
	    gAudioDriver.videoStartCount	= 0;
	    gAudioDriver.hVideoStartTimer 	= NTIMER_ScheduleTimer(	VIDEO_CHECK_TIMER_MS,
																AUDIO_P_VideoStart_Timer,
																&gAudioDriver,
																0);
	}

	gAudioDriver.bLiveAudioStarted[eAudioDecoderTypeDecode] = true;
	gAudioDriver.bIsStarted 								= true;
	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	return RetCode;
}

/****************************************************************************

****************************************************************************/

HDI_STATUS HDIStopAudioXt (DEVICE_NO decoder)
{
	DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "AudioDecoderState %d %d",
						gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode],
						gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru]));

	if (!AUDIO_P_EnabledAVDevice(decoder))
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "[%d]: NO_XCONNECTION", decoder));
		return NO_XCONNECTION;
	}

	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	//BCMASTM_Stop(BCMAstm_DecoderControl_Audio);

	if ((gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] == eAudioDecoderStateStarted) ||
		(gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] == eAudioDecoderStateStopPending))
	{
		NEXUS_SimpleAudioDecoder_Stop(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode]);

		gAudioDriver.AudioDecoderState[eAudioDecoderTypeDecode] = eAudioDecoderStateStopped;
	}

	if (gAudioNexus.hAudioDecoder[eAudioDecoderTypePassThru]&&
		((gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru] == eAudioDecoderStateStopped) ||
		(gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru] == eAudioDecoderStateStartPending)))
	{
		NEXUS_SimpleAudioDecoder_Stop(gAudioNexus.hAudioDecoder[eAudioDecoderTypePassThru]);

		gAudioDriver.AudioDecoderState[eAudioDecoderTypePassThru] = eAudioDecoderStateStopped;
	}

	gAudioDriver.bLiveAudioStarted[eAudioDecoderTypeDecode]		= false;
	gAudioDriver.bLiveAudioStarted[eAudioDecoderTypePassThru]	= false;
	gAudioDriver.bIsStarted = false;

	/*Post Unlock to NDS core*/
	if(gAudioDriver.AudioStatus.audio_state.state == AUDIO_RUNNING)
	{
		XCONNECTION Xconn;

		gAudioDriver.AudioStatus.audio_state.state 	= AUDIO_STOPPED;
		gAudioDriver.AudioStatus.change_mask 		= HDI_STATE_CHANGE;

		AUDIO_P_GetXconnection(0, &Xconn);

		gAudioDriver.AudioStatus.xconnection = Xconn;

		OSQPostToCore(	HDI_EV_AUDIO_STATUS_CHANGED_XT,
						&gAudioDriver.AudioStatus,
						sizeof(HDI_PL_AUDIO_STATUS_CHANGED_XT));

		gAudioDriver.LastReportedState = AUDIO_STOPPED;

		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "New STATE: %s", "AUDIO_STOPPED"));
	}

    /* If our VideoStart timer is running, cancel it now */
    if (gAudioDriver.hVideoStartTimer)
	{
		NTIMER_CancelTimer(gAudioDriver.hVideoStartTimer);
        gAudioDriver.hVideoStartTimer = NULL;
    }

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	return OK;
}

void stopDecoder()
{
	HDIStopAudioXt(g_decoder);
}


/****************************************************************************

****************************************************************************/
HDI_STATUS HDISetAC3Downmixing(AC3_DOWNMIX_METHODS downmixing)
{
	HDI_STATUS RetCode;
	NEXUS_Error ErrorCode;
	NEXUS_AudioDecoderCodecSettings	DecoderCodecSettings;

	return FEATURE_NOT_SUPPORTED;

	DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%d", downmixing));

	switch (downmixing)
	{
		case SURROUND_STEREO:
		case CONVENTIONAL_STEREO:
			break;
		default:
			return PARAMETER_ERROR;
	}

    NEXUS_AudioDecoder_GetCodecSettings(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
										NEXUS_AudioCodec_eAc3,
										&DecoderCodecSettings);

	DecoderCodecSettings.codec 									= NEXUS_AudioCodec_eAc3;
	DecoderCodecSettings.codecSettings.ac3.stereoDownmixMode	= mMapHDIAC3Downmix(downmixing);

	ErrorCode = NEXUS_AudioDecoder_SetCodecSettings(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
													&DecoderCodecSettings);

	if (ErrorCode != NEXUS_SUCCESS)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting the Audio decoder."));
		RetCode = NOT_OK;
	}
	else
	{
		RetCode = OK;
	}

	return RetCode;
}


/****************************************************************************

****************************************************************************/
HDI_STATUS HDIGetAudioStatusXt (DEVICE_NO 		decoder,
								AUDIO_STATUS 	*a_status_p)
{
	NEXUS_AudioDecoderStatus	DecoderStatus;
	unsigned int				NexusErrCode;

	/* This comment should be removed once confirmed with the audio video status
	 * from the STB bootup. Also need to remove the force return in HDIGetAudioStatusXt().
	 */
	return FEATURE_NOT_SUPPORTED;

	if (a_status_p == NULL)
	{
		return PARAMETER_ERROR;
	}

	if (!AUDIO_P_EnabledAVDevice(decoder))
	{
		return NO_XCONNECTION;
	}

	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	/* Initialize status structure to all zeros */
	BKNI_Memset((void*)a_status_p, 0, sizeof(AUDIO_STATUS));

	NexusErrCode = 	NEXUS_SimpleAudioDecoder_GetStatus(	gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode],
								 						&DecoderStatus);
#if 0
	printf("%s %d > Get Nexus Audio status EC[%d] DecoderStatus[%d] LastReportedState[%d][%s]"
						,	__FILE__
						,	__LINE__
						,	NexusErrCode
						,	DecoderStatus.started
						,	gAudioDriver.LastReportedState
						,	((gAudioDriver.LastReportedState == AUDIO_RUNNING)?"AUDIO_RUNNING":((gAudioDriver.LastReportedState == AUDIO_STOPPED)?"STOPPED":"ERROR") ) );
#endif

	/* Fill in the stop/start state */
	if(gAudioDriver.LastReportedState == AUDIO_RUNNING)
	{
		a_status_p->state = AUDIO_RUNNING;

		switch(DecoderStatus.codec)
		{
			case NEXUS_AudioCodec_eMpeg:
			{
				a_status_p->standard_id 					= MPEG;
				a_status_p->parameters.mpeg_status.layer	= mMapNexuxMpegLayer(DecoderStatus.codecStatus.mpeg.layer);
				a_status_p->parameters.mpeg_status.mode 	= mMapNexusMpegMode(DecoderStatus.codecStatus.mpeg.channelMode);
				a_status_p->parameters.mpeg_status.sampling_frequency = mMapNexusMpegSampleRate(DecoderStatus.sampleRate);
			}
			break;

			case NEXUS_AudioCodec_eAacLoas:
			case NEXUS_AudioCodec_eAac:
			case NEXUS_AudioCodec_eAacPlus/*NEXUS_AudioCodec_eAacPlusLoas*/:
			case NEXUS_AudioCodec_eAacPlusAdts:
			{
				// NOT_SUPPORTED_YET
				BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
				DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED %d", FEATURE_NOT_SUPPORTED));
				return (FEATURE_NOT_SUPPORTED);
			}
			break;

			case NEXUS_AudioCodec_eAc3:
   			case NEXUS_AudioCodec_eAc3Plus:
			{
				// NOT_SUPPORTED_YET
				BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
				DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED %d", FEATURE_NOT_SUPPORTED));
				return (FEATURE_NOT_SUPPORTED);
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

#ifdef NEVER
	if ( DecoderStatus.started )
	{
		a_status_p->state = AUDIO_RUNNING;
	}
	else
	{
		a_status_p->state = AUDIO_STOPPED;
	}
#endif /* NEVER */

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	return OK;
}


/****************************************************************************

****************************************************************************/
HDI_STATUS HDISetAudioRouting (AUDIO_ROUTING routing_mode)
{
	NEXUS_Error                         ErrorCode;
	HDI_STATUS                          RetCode;
    NEXUS_SimpleAudioDecoderSettings    DecoderSettings;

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
	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

    NEXUS_SimpleAudioDecoder_GetSettings(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode], &DecoderSettings);

	/*
    	The volume matrix is has a format where the inputs are the rows and outputs are the columns.
    	So for normal stereo the diagonal is of value NEXUS_AUDIO_VOLUME_LINEAR_NORMAL. These
    	matrix values can manipulated to get the proper mixing between the inputs to get the
    	desired outputs.
    	We need to use this method for the AUDIO_MONO effect.
	*/

	/*Volume Matrix should be set default for LEFT,RIGHT and STEREO*/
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
    ErrorCode = NEXUS_SimpleAudioDecoder_SetSettings(gAudioNexus.hAudioDecoder[eAudioDecoderTypeDecode], &DecoderSettings);
	if (ErrorCode != NEXUS_SUCCESS)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error setting the Audio decoder settings."));
		RetCode = NOT_OK;
	}
	else
	{
		RetCode = OK;
	}

	if (RetCode == OK)
	{
		/* For the AUDIO_LEFT & AUDIO_RIGHT modes we need to manipulate the
		   audio output setting to get the desired effect */

        NxClient_AudioSettings  outputSettings;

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

		ErrorCode = NxClient_SetAudioSettings(&outputSettings);

		if (ErrorCode != NEXUS_SUCCESS)
		{
			DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error starting the Audio decoder."));
			RetCode = NOT_OK;
		}
		else
		{
			RetCode = OK;
		}
	}
	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	return RetCode;
}


/****************************************************************************

****************************************************************************/
HDI_STATUS HDISetAudioLevels (BYTE left_level, BYTE right_level)
{
	NEXUS_Error	            ErrorCode;
	HDI_STATUS	            RetCode;
	int 		            leftadj,
				            rightadj;
	NxClient_AudioSettings  OutputSettings;

	DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%d %d", left_level, right_level));

	/* Check parameter */
	if (left_level < gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel ||
		left_level > gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Left[%d] Min[%d] Max[%d]"
												, left_level
												, gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel
												, gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel ));
		return PARAMETER_ERROR;
	}

	if (right_level < gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel ||
		right_level > gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Right[%d] Min[%d] Max[%d]"
												, right_level
												, gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel
												, gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel ));
		return PARAMETER_ERROR;
	}

	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	/* Adjust levels so that are all between 0 and NUM_AUDIO_LEVELS */
	left_level 	= (left_level - MIN_AUDIO_LEVEL);
	right_level = (right_level - MIN_AUDIO_LEVEL);

	if(gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType == NEXUS_AudioVolumeType_eDecibel)
	{
		leftadj 	= gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[left_level];
		rightadj 	= gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[right_level];
	}
	else
	{
		leftadj		= left_level*(NEXUS_AUDIO_VOLUME_LINEAR_NORMAL- NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
		rightadj	= right_level*(NEXUS_AUDIO_VOLUME_LINEAR_NORMAL- NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
	}

	NxClient_GetAudioSettings(&OutputSettings);

	DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "{leftVolume[%d] rightVolume[%d]} {LV[%d] RV[%d]} VolTyp[%d]"
										,	OutputSettings.leftVolume
										,	OutputSettings.rightVolume
										,	leftadj
										,	rightadj
										,	OutputSettings.volumeType));

	OutputSettings.leftVolume 	    = leftadj;
	OutputSettings.rightVolume 	    = rightadj;

    OutputSettings.dac.leftVolume 	= leftadj;
	OutputSettings.dac.leftVolume 	= rightadj;
	OutputSettings.volumeType	    = gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;

	if(gAudioDriver.bHasHdmiOutput)
	{
		OutputSettings.hdmi.leftVolume 	= leftadj;
		OutputSettings.hdmi.leftVolume 	= rightadj;
		OutputSettings.hdmi.volumeType	= gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
	}

	if(gAudioDriver.bHasSpdifOutput)
	{
		OutputSettings.spdif.leftVolume     = leftadj;
		OutputSettings.spdif.rightVolume    = rightadj;
		OutputSettings.spdif.volumeType		= gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
	}

    ErrorCode = NxClient_SetAudioSettings(&OutputSettings);
	if (ErrorCode == NEXUS_SUCCESS)
	{
		RetCode	= OK;
	}
	else
	{
		RetCode	= NOT_OK;
	}
	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	return RetCode;
}


/****************************************************************************

****************************************************************************/
HDI_STATUS HDISetAudioMute (BOOLEAN mute)
{
    HDI_STATUS hdiStatus = OK;

    BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

    if (gAudioDriver.bAudioMute == mute)
	{
        /* State hasn't changed - nothing to do */
        goto noErrComplete;
    }

    gAudioDriver.bAudioMute = mute;

    if (gAudioDriver.operatingMode != NORMAL_MODE)
	{
        /* If the system state isn't NORMAL_MODE, change the driver state only,
           not the hardware
        */
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Inv Operating Mode"));
        goto noErrComplete;
    }

    hdiStatus = AUDIO_P_SetAudioMute(mute);

noErrComplete:
    BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

    return hdiStatus;
}

/****************************************************************************

****************************************************************************/
HDI_STATUS HDIPlaySoundFileXt(	DEVICE_NO decoder,
								AUDIO_TYPE audio_type,
								UBYTE *audio_sample,
								ULONG number_of_bytes,
								ULONG event_qualifier)
{
	HDI_STATUS	RetCode;
	eAudioDecoderState			DecoderState;
	XCONNECTION Xconn;

#ifndef PCM_PLAYBACK_SUPPORT
	return FEATURE_NOT_SUPPORTED;
#endif //!PCM_PLAYBACK_SUPPORT

	DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "(%d, %d, %x, %d %d)"
											,	decoder
											,	audio_type
											,	audio_sample
											,	number_of_bytes
											,	event_qualifier));

	if (AUDIO_P_IsValidAVDevice(decoder) != OK)
	{
		return PARAMETER_ERROR;
	}

	if ((audio_type != MPEG1_PES) && (audio_type != MPEG2_PES))
	{
		return PARAMETER_ERROR;
	}

	if (audio_sample == NULL)
	{
		return PARAMETER_ERROR;
	}

	if (number_of_bytes == 0)
	{
		return PARAMETER_ERROR;
	}

	RetCode = OK;

	/* Stop any existing playback first */
	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	if (gSoundFilePlay.State != eAudioDecoderStateStopped)
	{
		gSoundFilePlay.State = eAudioDecoderStateStopPending;
	}

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	/* Now wait for it to stop */
	do
	{
		BKNI_AcquireMutex(gAudioDriver.hAudioMutex);
		DecoderState = gSoundFilePlay.State;
		BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
	} while (DecoderState != eAudioDecoderStateStopped);

	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	gSoundFilePlay.Decoder 						= decoder;
	gSoundFilePlay.pBuffer 						= audio_sample;
	gSoundFilePlay.NumBytes						= number_of_bytes;
	gSoundFilePlay.PlaybackDone.event_qualifier = event_qualifier;

	AUDIO_P_GetXconnection(0, &Xconn);

	gSoundFilePlay.PlaybackDone.xconnection = Xconn;
	gSoundFilePlay.Type 					= audio_type;
	gSoundFilePlay.State 					= eAudioDecoderStateStartPending;

	BKNI_SetEvent(gSoundFilePlay.gAudioPlaybackEvent);
	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	return(RetCode);
}


/****************************************************************************

****************************************************************************/
HDI_STATUS HDIStopSoundFileXt(DEVICE_NO decoder)
{
	DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "[%d]", decoder));

#ifndef PCM_PLAYBACK_SUPPORT
	return FEATURE_NOT_SUPPORTED;
#endif //!PCM_PLAYBACK_SUPPORT

	/*
	  Not sure if there is a way to stop an ongoing sound file playback.
	*/
	if (AUDIO_P_IsValidAVDevice(decoder) != OK)
	{
		return PARAMETER_ERROR;
	}

	BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	if (gSoundFilePlay.State != eAudioDecoderStateStopped)
	{
		gSoundFilePlay.State = eAudioDecoderStateStopPending;
	}

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);

	return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISetAC3DynamicRangeMode (AC3_DYN_RANGE mode)
{
    gAc3DynRange = mode;
	DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "gAc3DynRange %d", gAc3DynRange));
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISetDolbyDigitalOpMode(DOLBY_OP_MODE mode)
{
    gDolbyOpMode = mode;
	DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "gDolbyOpMode %d", gDolbyOpMode));
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISetDigitalAudioMute (BOOLEAN mute)
{
	NxClient_AudioSettings	OutputSettings;
	HDI_STATUS 				hdistatus = NOT_OK;
	NEXUS_Error 			ErrorCode;

    BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	NxClient_GetAudioSettings(&OutputSettings);

	if (mute)
	{
	    if(gAudioDriver.bHasSpdifOutput == true)
	    {
		    OutputSettings.hdmi.muted	= true;
		}

		if(gAudioDriver.bHasSpdifOutput == true)
		{
		    OutputSettings.spdif.muted	= true;
		}
	}
	else
	{
	    if(gAudioDriver.bHasSpdifOutput == true)
	    {
		    OutputSettings.hdmi.muted	= false;
		}

		if(gAudioDriver.bHasSpdifOutput == true)
		{
		    OutputSettings.spdif.muted	= false;
		}
	}

	ErrorCode = NxClient_SetAudioSettings(&OutputSettings);

	if (ErrorCode != NEXUS_SUCCESS)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error setting HDISetDigitalAudioMute EC[%d]",ErrorCode));

		BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
		return NOT_OK;
	}

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
	return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISetDigitalAudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output, DIGITAL_AUDIO_SOURCES source )
{
	NEXUS_Error 			ErrorCode;
	NxClient_AudioSettings	OutputSettings;

    BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	NxClient_GetAudioSettings(&OutputSettings);

	DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Decoder[%d] Op[%d] Aud.Src[%d], %d %d"
															,	decoder
															,	output
															,	source
															,   OutputSettings.hdmi.outputMode
															,   OutputSettings.spdif.outputMode));
	if((output == HDMI_OUTPUT) && (gAudioDriver.bHasHdmiOutput == true))
	{
		switch (source)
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
		switch (source)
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

	ErrorCode = NxClient_SetAudioSettings(&OutputSettings);

	if (ErrorCode != NEXUS_SUCCESS)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Error EC[%d]",ErrorCode));
		BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
		return NOT_OK;
	}

	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
	return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIStartDigitalAudioXt(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output )
{
	DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_IMPLEMENTED %d", FEATURE_NOT_IMPLEMENTED));
	return (FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIStopDigitalAudioXt(DEVICE_NO decoder, DIGITAL_AUDIO_OUTPUT output)
{
	DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_IMPLEMENTED %d", FEATURE_NOT_IMPLEMENTED));
	return (FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISetDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT output, USHORT delay )
{
	NxClient_AudioSettings	OutputSettings;
	NEXUS_Error				ErrorCode;

    BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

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
		BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
		return NOT_OK;
	}
	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
	return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISetDigitalAudioLevel(DIGITAL_AUDIO_OUTPUT output, BYTE volume_level)
{
	NxClient_AudioSettings		OutputSettings;
	NEXUS_Error					ErrorCode;
	HDI_STATUS					RetCode;
	BYTE						left_level,
								right_level;
	int 						leftadj,
								rightadj;

    BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

	DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%d", volume_level));

	/* Check parameter */
	if (volume_level < gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel ||
		volume_level > gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel)
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Left[%d] Min[%d] Max[%d]"
												, left_level
												, gAudioDriver.pAudioConfig->AudioLevels.minAudioLevel
												, gAudioDriver.pAudioConfig->AudioLevels.maxAudioLevel ));
		return PARAMETER_ERROR;
	}
	/* Adjust levels so that are all between 0 and NUM_AUDIO_LEVELS */
	left_level 	= (volume_level - MIN_AUDIO_LEVEL);
	right_level = (volume_level - MIN_AUDIO_LEVEL);

	if(gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType == NEXUS_AudioVolumeType_eDecibel)
	{
		leftadj		= gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[left_level];
		rightadj 	= gAudioDriver.pAudioConfig->AudioLevels.AudioVolumeTblDb[right_level];
	}
	else
	{
		leftadj		= left_level * (NEXUS_AUDIO_VOLUME_LINEAR_NORMAL - NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
		rightadj    = right_level * (NEXUS_AUDIO_VOLUME_LINEAR_NORMAL - NEXUS_AUDIO_VOLUME_LINEAR_MIN) / (NUM_AUDIO_LEVELS - 1);
	}

	NxClient_GetAudioSettings(&OutputSettings);

	DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Driver{L.V[%d] R.V[%d]} Calculatd{L.V[%d] R.V[%d]} VolTyp %d:%d"
										,	OutputSettings.leftVolume
										,	OutputSettings.rightVolume
										,	leftadj
										,	rightadj
										,	OutputSettings.volumeType
										,	gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType));

	if((HDMI_OUTPUT == output) && (gAudioDriver.bHasHdmiOutput == true))
	{
		OutputSettings.hdmi.leftVolume 	= leftadj;
		OutputSettings.hdmi.rightVolume = rightadj;
		OutputSettings.hdmi.volumeType	= gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
	}
	else if((IEC958_OUTPUT == output) && (gAudioDriver.bHasSpdifOutput == true))
	{
	    if(gAudioDriver.bHasSpdifOutput == true)
	    {
    		OutputSettings.spdif.leftVolume		= leftadj;
    		OutputSettings.spdif.rightVolume	= rightadj;
    		OutputSettings.spdif.volumeType		= gAudioDriver.pAudioConfig->AudioLevels.eAudioVolumeType;
        }
	}

	if(NEXUS_SUCCESS != (ErrorCode = NxClient_SetAudioSettings(&OutputSettings)))
	{
		DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "SetDigitalAudioDelay EC[%d]",ErrorCode));
		BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
		return NOT_OK;
	}
	BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
	return OK;
}

HDI_STATUS HDISetIEC958AudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_SOURCES source)
{
    NEXUS_Error             ErrorCode;
    NxClient_AudioSettings  OutputSettings;

    if(gAudioDriver.bHasSpdifOutput != true)
    {
        DBG_ERR_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "FEATURE_NOT_SUPPORTED"));
        return FEATURE_NOT_SUPPORTED;
    }

    BKNI_AcquireMutex(gAudioDriver.hAudioMutex);

    NxClient_GetAudioSettings(&OutputSettings);

    DBG_MSG_AUDIO((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Decoder[%d] Aud.Src[%d], %d %d"
                                                            ,   decoder
                                                            ,   source
                                                            ,   OutputSettings.hdmi.outputMode
                                                            ,   OutputSettings.spdif.outputMode));
    switch (source)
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
        BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
        return NOT_OK;
    }

    BKNI_ReleaseMutex(gAudioDriver.hAudioMutex);
    return OK;
}

